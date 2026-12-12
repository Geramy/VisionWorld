#include <VWClientCore/Ownership/PlanTiles.hpp>

namespace vw::client {

land::TileSet PlanTiles::of(const land::CityPlan& city, AreaId area) {
    std::array<land::TileSet::Row, land::Tile::kPerSide> rows{};
    for (std::int32_t z = 0; z < land::Tile::kPerSide; ++z) {
        for (std::int32_t x = 0; x < land::Tile::kPerSide; ++x) {
            if (city.is_claimed() && city.at({.x = x, .z = z}).id == area) {
                rows[static_cast<std::size_t>(z)] |= land::TileSet::Row{1} << static_cast<unsigned>(x);
            }
        }
    }
    return land::TileSet::from_rows(rows);
}

}  // namespace vw::client
