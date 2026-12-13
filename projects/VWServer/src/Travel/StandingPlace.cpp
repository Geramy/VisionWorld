#include <VWServer/Travel/StandingPlace.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace vw::server {
namespace {

/// For a life-size avatar.
constexpr float kStepMetres = 0.5F;

/// Places in the order of sunflower seeds fill the ground evenly from the middle outwards.
/// Neighbours are then kSeedsApart times as far from each other as the first is from the middle.
const auto kGoldenAngle = std::numbers::pi_v<float> * (3.0F - std::sqrt(5.0F));
constexpr float kSeedsApart = 1.7F;

/// How far the ground may rise or fall in one metre.
constexpr float kSteepest = 0.8F;

}  // namespace

bool StandingPlace::is_known(const LandStore& land, const wire::WorldPosition& wanted,
                             const PlayerSession& who, float reach) {
    const auto far = (reach + kStepMetres) * who.avatar().scale();
    auto is_known = true;
    for (const auto& way : {wire::Vec3{far, 0, far}, wire::Vec3{-far, 0, far},
                            wire::Vec3{far, 0, -far}, wire::Vec3{-far, 0, -far}}) {
        const auto place = moved_by(wanted, way);
        // Asks for all four, so that they are worked out at once.
        is_known = (!TerrainChunkId::containing(place).is_valid() ||
                    land.known_height_at(place).has_value()) && is_known;
    }
    return is_known;
}

std::optional<wire::WorldPosition> StandingPlace::near(const wire::WorldPosition& wanted,
                                                       const PlayerSession& who, float reach) {
    if (const auto place = at(wanted, who)) {
        return place;
    }
    const auto room = kRoomMetres * who.avatar().scale();
    for (auto seed = 1.0F;; ++seed) {
        const auto metres = room / kSeedsApart * std::sqrt(seed);
        if (metres > reach * who.avatar().scale()) {
            return std::nullopt;
        }
        if (metres < room) {
            continue;
        }
        const auto angle = seed * kGoldenAngle;
        if (const auto place = at(moved_by(wanted, {metres * std::sin(angle), 0.0F,
                                                    metres * std::cos(angle)}), who)) {
            return place;
        }
    }
}

std::optional<wire::WorldPosition> StandingPlace::at(const wire::WorldPosition& place,
                                                     const PlayerSession& who) {
    if (!TerrainChunkId::containing(place).is_valid() || is_taken(place, who)) {
        return std::nullopt;
    }
    const auto height = land_.known_height_at(place);
    if (!height) {
        return std::nullopt;
    }
    const auto& local = place.local();
    const wire::WorldPosition ground{
        place.sector_x(), place.sector_z(),
        wire::Vec3{local.x(), *height, local.z()}};
    if (ground.local().y() < land_.known_water_at(place) ||
        is_steep(ground, kStepMetres * who.avatar().scale()) || !may_enter_(ground)) {
        return std::nullopt;
    }
    return ground;
}

bool StandingPlace::is_steep(const wire::WorldPosition& ground, float step) {
    const std::array<wire::Vec3, 4> steps{wire::Vec3{step, 0, 0}, wire::Vec3{-step, 0, 0},
                                          wire::Vec3{0, 0, step}, wire::Vec3{0, 0, -step}};
    return std::ranges::any_of(steps, [&](const wire::Vec3& way) {
        const auto beside = moved_by(ground, way);
        if (!TerrainChunkId::containing(beside).is_valid()) {
            return true;
        }
        const auto height = land_.known_height_at(beside);
        return !height || std::abs(*height - ground.local().y()) > kSteepest * step;
    });
}

bool StandingPlace::is_taken(const wire::WorldPosition& place, const PlayerSession& who) const {
    const auto scale = who.avatar().scale();
    const auto people = crowd_.near(place, kRoomMetres * std::max(scale, crowd_.largest_scale()));
    return std::ranges::any_of(people, [&](const CrowdMap::Person& other) {
        const auto way = offset_between(place, other.position);
        return other.player != who.player() &&
               std::hypot(way.x(), way.z()) < kRoomMetres * std::max(scale, other.scale);
    });
}

}  // namespace vw::server
