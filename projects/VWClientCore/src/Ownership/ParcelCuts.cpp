#include <VWClientCore/Ownership/ParcelCuts.hpp>

#include <VWClientCore/Ownership/PlanTiles.hpp>

namespace vw::client {

std::vector<ParcelCuts::Cut> ParcelCuts::around(const land::CityPlan& city,
                                                const land::Tile& place) {
    if (!city.is_claimed()) {
        return {};
    }
    const auto area = city.at(place).id;
    const auto whole = PlanTiles::of(city, area);
    // What is left of the city itself may be in several pieces.
    const bool is_city = area == city.city;
    std::vector<Cut> cuts;
    for (const std::int32_t tiles : {2, 4, 8, 16}) {
        const land::Tile corner{.x = place.x / tiles * tiles, .z = place.z / tiles * tiles};
        const auto piece = land::TileSet::rectangle(corner, tiles, tiles);
        const auto rest = whole - piece;
        if (whole.includes(piece) && !rest.empty() && rest.is_wide_enough() &&
            (is_city || rest.hangs_together())) {
            cuts.push_back({tiles * land::Tile::kSizeMetres, piece});
        }
    }
    return cuts;
}

}  // namespace vw::client
