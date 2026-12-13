#include <VWServer/Travel/OpenView.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace vw::server {
namespace {

constexpr int kDirections = 16;
constexpr float kEyeMetres = 1.6F;

/// Further away, a person covers little of the view.
constexpr float kNearMetres = 8.0F;
/// Half as wide as what one sees clearly without turning the head, as a cosine: 30 degrees.
constexpr float kAhead = 0.866F;

}  // namespace

float OpenView::from(const PlayerSession& who) const {
    const auto& feet = who.avatar().position();
    const auto eye = moved_by(feet, {0.0F, kEyeMetres * who.avatar().scale(), 0.0F});
    const auto people = crowd_.near(feet, kNearMetres);

    auto best = std::numeric_limits<float>::max();
    auto best_yaw = 0.0F;
    for (int i = 0; i < kDirections; ++i) {
        const auto yaw = 2.0F * std::numbers::pi_v<float> * static_cast<float>(i) /
                         static_cast<float>(kDirections);
        const wire::Vec3 way{-std::sin(yaw), 0.0F, -std::cos(yaw)};
        auto hidden = rise(eye, way);
        for (const auto& person : people) {
            const auto offset = offset_between(feet, person.position);
            const auto metres = std::hypot(offset.x(), offset.z());
            const auto ahead = offset.x() * way.x() + offset.z() * way.z();
            if (person.player != who.player() && ahead > kAhead * metres) {
                hidden += 1.0F - metres / kNearMetres;
            }
        }
        if (hidden < best) {
            best = hidden;
            best_yaw = yaw;
        }
    }
    return best_yaw;
}

float OpenView::rise(const wire::WorldPosition& eye, const wire::Vec3& way) const {
    auto steepest = -std::numeric_limits<float>::max();
    for (const auto metres : {5.0F, 20.0F, 60.0F, 150.0F}) {
        const auto there = moved_by(eye, {way.x() * metres, 0.0F, way.z() * metres});
        if (!TerrainChunkId::containing(there).is_valid()) {
            continue;
        }
        if (const auto height = land_.known_height_at(there)) {
            steepest = std::max(steepest, (std::max(*height, kSeaLevelMetres) - eye.local().y()) /
                                              metres);
        }
    }
    return steepest;
}

}  // namespace vw::server
