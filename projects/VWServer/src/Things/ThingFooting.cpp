#include <VWServer/Things/ThingFooting.hpp>

#include <VWLand/Things/ThingCell.hpp>
#include <VWShared/Things/Footprint.hpp>
#include <VWShared/Things/ThingSize.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

/// The cells that can have the middle of a thing which reaches as far as `metres`.
struct CellSpan {
    explicit CellSpan(float metres) {
        // Half of the longest way through the largest thing.
        constexpr float kFurthest = 0.0009F * things::ThingSize::kLargest;
        constexpr float kCell = land::ThingCell::kTiles * land::Tile::kSizeMetres;
        first = std::max(static_cast<std::int32_t>(std::floor((metres - kFurthest) / kCell)), 0);
        last = std::min(static_cast<std::int32_t>(std::floor((metres + kFurthest) / kCell)),
                        land::ThingCell::kPerSide - 1);
    }
    std::int32_t first = 0;
    std::int32_t last = 0;
};

}  // namespace

std::optional<float> ThingFooting::at(const land::LandBooks& books, const wire::WorldPosition& feet,
                                      const LandStore& ground) {
    const auto land = ground.known_footing_at(feet);
    const auto height = height_of(feet);
    if (!land || height <= *land + kOnLandMetres) {
        return land;
    }
    const auto* site = books.land.sites().at(feet);
    if (site == nullptr) {
        return land;
    }
    const auto city = site->ground.areas().front()->city;
    if (books.things.cells_of(city).empty()) {
        return land;
    }
    const auto here = site->frame.local(feet);
    // As high in the city as the land is there.
    const auto lowest = here.y - (height - *land);
    auto best = lowest;
    const CellSpan rows{here.z};
    const CellSpan columns{here.x};
    for (auto z = rows.first; z <= rows.last; ++z) {
        for (auto x = columns.first; x <= columns.last; ++x) {
            for (const auto id : books.things.cell_at(city, {.x = x, .z = z}).things) {
                const auto& placed = *books.things.things().find(id);
                if (!books.shows(placed) || placed.thing.hold != things::Hold::Fixed) {
                    continue;
                }
                const auto box = things::Footprint::of(placed.thing.form, placed.thing.pose);
                const bool is_on_it = here.x >= box.low.x - kBesideMetres &&
                                      here.x <= box.high.x + kBesideMetres &&
                                      here.z >= box.low.z - kBesideMetres &&
                                      here.z <= box.high.z + kBesideMetres && here.y >= box.low.y;
                best = is_on_it ? std::max(best, std::min(here.y, box.high.y)) : best;
            }
        }
    }
    return *land + (best - lowest);
}

}  // namespace vw::server
