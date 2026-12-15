#include <VWServer/Things/ThingFooting.hpp>

#include <VWLand/Things/ThingCell.hpp>
#include <VWLoose/Things/ModelMeshRay.hpp>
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
                                      const LandStore& ground, loose::ModelMeshBank* meshes) {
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
                const bool in_xz = here.x >= box.low.x - kBesideMetres &&
                                   here.x <= box.high.x + kBesideMetres &&
                                   here.z >= box.low.z - kBesideMetres &&
                                   here.z <= box.high.z + kBesideMetres && here.y >= box.low.y;
                if (!in_xz) {
                    continue;
                }
                if (placed.thing.form.model &&
                    placed.thing.collision != things::CollisionShape::Box && meshes != nullptr) {
                    if (const auto entry = meshes->find(placed.thing.form.model->file)) {
                        const float ray_top = std::min(here.y + 0.5F, box.high.y + 0.1F);
                        const float ray_bot = box.low.y - 0.1F;
                        if (ray_top > ray_bot) {
                            const avatar::Vector3 from{here.x, ray_top, here.z};
                            const avatar::Vector3 way{0.0F, ray_bot - ray_top, 0.0F};
                            if (const auto hit =
                                    loose::ray_hits_model_mesh(*entry, placed.thing, from, way)) {
                                const float surface_y = ray_top + hit->part * (ray_bot - ray_top);
                                best = std::max(best, std::min(here.y, surface_y));
                            }
                        }
                        continue;
                    }
                }
                best = std::max(best, std::min(here.y, box.high.y));
            }
        }
    }
    return *land + (best - lowest);
}

}  // namespace vw::server
