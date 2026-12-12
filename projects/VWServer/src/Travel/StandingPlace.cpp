#include <VWServer/Travel/StandingPlace.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace vw::server {
namespace {

/// All for a life-size avatar.
constexpr std::array kRingMetres{2.0F, 4.0F, 6.0F, 8.0F};
constexpr int kPlacesPerRing = 8;
constexpr float kStepMetres = 0.5F;
constexpr float kRoomMetres = 0.8F;

/// How far the ground may rise or fall in one metre.
constexpr float kSteepest = 0.8F;

}  // namespace

std::optional<wire::WorldPosition> StandingPlace::near(const wire::WorldPosition& wanted,
                                                       const PlayerSession& who) {
    if (const auto place = at(wanted, who)) {
        return place;
    }
    for (const auto ring : kRingMetres) {
        const auto metres = ring * who.avatar().scale();
        for (int i = 0; i < kPlacesPerRing; ++i) {
            const auto angle = 2.0F * std::numbers::pi_v<float> * static_cast<float>(i) /
                               static_cast<float>(kPlacesPerRing);
            if (const auto place = at(moved_by(wanted, {metres * std::sin(angle), 0.0F,
                                                        metres * std::cos(angle)}), who)) {
                return place;
            }
        }
    }
    return std::nullopt;
}

std::optional<wire::WorldPosition> StandingPlace::at(const wire::WorldPosition& place,
                                                     const PlayerSession& who) {
    if (!TerrainChunkId::containing(place).is_valid()) {
        return std::nullopt;
    }
    const auto& local = place.local();
    const wire::WorldPosition ground{
        place.sector_x(), place.sector_z(),
        wire::Vec3{local.x(), land_.height_at(place), local.z()}};
    if (ground.local().y() < kSeaLevelMetres ||
        is_steep(ground, kStepMetres * who.avatar().scale()) || is_taken(ground, who) ||
        !may_enter_(ground)) {
        return std::nullopt;
    }
    return ground;
}

bool StandingPlace::is_steep(const wire::WorldPosition& ground, float step) {
    const std::array<wire::Vec3, 4> steps{wire::Vec3{step, 0, 0}, wire::Vec3{-step, 0, 0},
                                          wire::Vec3{0, 0, step}, wire::Vec3{0, 0, -step}};
    return std::ranges::any_of(steps, [&](const wire::Vec3& way) {
        const auto beside = moved_by(ground, way);
        return !TerrainChunkId::containing(beside).is_valid() ||
               std::abs(land_.height_at(beside) - ground.local().y()) > kSteepest * step;
    });
}

bool StandingPlace::is_taken(const wire::WorldPosition& ground, const PlayerSession& who) const {
    return std::ranges::any_of(sessions_, [&](const auto& entry) {
        const auto& other = entry.second;
        const auto room = kRoomMetres * std::max(who.avatar().scale(), other.avatar().scale());
        return other.player() != who.player() &&
               length(offset_between(ground, other.avatar().position())) < room;
    });
}

}  // namespace vw::server
