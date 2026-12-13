#include <VWShared/Things/Footprint.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace vw::things {
namespace {

/// How far a turned box reaches from its middle along one axis. `sides` are its turned half
/// sides, seen along that axis.
float reach(float x, float y, float z) {
    return std::abs(x) + std::abs(y) + std::abs(z);
}

std::int32_t tile(float number) {
    return std::clamp(static_cast<std::int32_t>(number), 0, land::Tile::kPerSide - 1);
}

}  // namespace

Footprint Footprint::of(const ThingForm& form, const ThingPose& pose) {
    const auto rotation = pose.turn.rotation();
    const auto half = form.size.metres() * 0.5F;
    const auto x = rotation.turn({half.x, 0.0F, 0.0F});
    const auto y = rotation.turn({0.0F, half.y, 0.0F});
    const auto z = rotation.turn({0.0F, 0.0F, half.z});
    const avatar::Vector3 size{reach(x.x, y.x, z.x), reach(x.y, y.y, z.y), reach(x.z, y.z, z.z)};
    const auto middle = pose.place.metres();
    return {.low = middle - size, .high = middle + size};
}

bool Footprint::is_inside_city() const {
    return low.x >= 0.0F && low.z >= 0.0F && high.x <= ThingPlace::kCityMetres &&
           high.z <= ThingPlace::kCityMetres;
}

land::Tile Footprint::low_tile() const {
    return {.x = tile(std::floor(low.x / land::Tile::kSizeMetres)),
            .z = tile(std::floor(low.z / land::Tile::kSizeMetres))};
}

land::Tile Footprint::high_tile() const {
    return {.x = tile(std::ceil(high.x / land::Tile::kSizeMetres) - 1.0F),
            .z = tile(std::ceil(high.z / land::Tile::kSizeMetres) - 1.0F)};
}

}  // namespace vw::things
