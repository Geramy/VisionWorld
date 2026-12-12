#include <VWLand/Geometry/GroundBox.hpp>

#include <algorithm>
#include <cmath>

namespace vw::land {
namespace {

std::int64_t city_start(std::int32_t sector) {
    return std::int64_t{sector} * Tile::kPerSide;
}

std::int64_t low_tile(std::int32_t sector, double metres) {
    return city_start(sector) + static_cast<std::int64_t>(std::floor(metres / Tile::kSizeMetres));
}

std::int64_t high_tile(std::int32_t sector, double metres) {
    return city_start(sector) + static_cast<std::int64_t>(std::ceil(metres / Tile::kSizeMetres)) - 1;
}

bool is_fine(float half) {
    return half >= 0.0F && half <= GroundBox::kMaxHalfMetres;
}

}  // namespace

std::optional<GroundBox> GroundBox::around(const wire::WorldPosition& centre, float half_x,
                                           float half_z) {
    if (!is_valid(centre) || !is_fine(half_x) || !is_fine(half_z)) {
        return std::nullopt;
    }
    const double x = centre.local().x();
    const double z = centre.local().z();
    GroundBox box{.low_x = low_tile(centre.sector_x(), x - half_x),
                  .low_z = low_tile(centre.sector_z(), z - half_z),
                  .high_x = high_tile(centre.sector_x(), x + half_x),
                  .high_z = high_tile(centre.sector_z(), z + half_z)};
    // A box without width on a border still stands somewhere.
    box.high_x = std::max(box.high_x, box.low_x);
    box.high_z = std::max(box.high_z, box.low_z);
    return box;
}

}  // namespace vw::land
