#include <VWClientCore/Waypoints/WayToPlace.hpp>

#include <VWShared/Globe/Ball.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

wire::Vec3 WayToPlace::from(const wire::Vec3& eyes, const wire::WorldPosition& place, const Scene& scene,
                            const std::optional<float>& ground) {
    const auto there = scene.from(at_height(place, std::max(height_of(place), kSeaLevelMetres)));
    const auto x = there.x() - eyes.x();
    const auto z = there.z() - eyes.z();
    const auto y = ground.value_or(there.y()) - eyes.y();
    // Nearer than this nobody can tell the ground from a plane.
    constexpr auto kPlaneMetres = 1'000.0F;
    const auto level = std::hypot(x, z);
    const auto way = offset_between(scene.at({eyes.x(), 0.0F, eyes.z()}), place);
    const auto metres = std::hypot(way.x(), way.z());
    if (metres < kPlaneMetres) {
        return {x, y, z};
    }
    const auto horizon =
        -std::sqrt(2.0F * std::max(eyes.y(), 0.0F) / static_cast<float>(globe::Ball::kRadiusMetres));
    if (level < 1.0F) {
        // Right on the other side every way is as short.
        return {0.0F, horizon * metres, -metres};
    }
    const auto longer = metres / level;
    return {x * longer, std::max(y * longer, horizon * metres), z * longer};
}

}  // namespace vw::client
