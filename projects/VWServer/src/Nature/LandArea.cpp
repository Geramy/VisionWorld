#include <VWServer/Nature/LandArea.hpp>

#include <VWServer/Nature/Drainage.hpp>
#include <VWServer/Nature/ExactMath.hpp>
#include <VWServer/Nature/ReliefMaker.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

constexpr auto kClimateMetres = 1'024.0;

}  // namespace

std::shared_ptr<const LandArea> LandArea::make(const LandPlan& plan, const StartHill& hill,
                                               const FineGround& fine, const LandAreaId& id,
                                               const std::atomic<bool>& should_stop) {
    auto relief = ReliefMaker{plan, hill, id}.make(should_stop);
    if (!relief) {
        return nullptr;
    }
    const Drainage drainage{*relief};
    return std::shared_ptr<const LandArea>{new LandArea{plan, hill, fine, *relief, drainage}};
}

LandArea::LandArea(const LandPlan& plan, const StartHill& hill, const FineGround& fine,
                   const Relief& relief, const Drainage& drainage)
    : hill_(hill),
      fine_(fine),
      ground_(relief),
      rivers_(relief, drainage),
      corner_x_(relief.corner_x),
      corner_z_(relief.corner_z) {
    read_climate(plan, relief);
}

void LandArea::read_climate(const LandPlan& plan, const Relief& relief) {
    const auto metres = static_cast<double>(relief.heights.side()) * relief.cell_metres;
    deserts_ = Grid<float>{static_cast<std::size_t>(metres / kClimateMetres) + 2};
    for (std::size_t j = 0; j < deserts_.side(); ++j) {
        for (std::size_t i = 0; i < deserts_.side(); ++i) {
            const auto x = corner_x_ + static_cast<double>(i) * kClimateMetres;
            const auto z = corner_z_ + static_cast<double>(j) * kClimateMetres;
            deserts_[deserts_.index(i, j)] =
                static_cast<float>(exact::step(0.36, 0.2, plan.moisture(x, z)) *
                                   exact::step(0.4, 0.55, plan.warmth(x, z)));
        }
    }
}

double LandArea::desert(double x, double z) const {
    const auto across = (x - corner_x_) / kClimateMetres;
    const auto along = (z - corner_z_) / kClimateMetres;
    const auto left = std::floor(across);
    const auto near = std::floor(along);
    const auto last = static_cast<double>(deserts_.side()) - 1.0;
    if (left < 0.0 || near < 0.0 || left >= last || near >= last) {
        return 0.0;
    }
    const auto cell = deserts_.index(static_cast<std::size_t>(left), static_cast<std::size_t>(near));
    const auto side = deserts_.side();
    return exact::mix(
        exact::mix(double{deserts_[cell]}, double{deserts_[cell + 1]}, across - left),
        exact::mix(double{deserts_[cell + side]}, double{deserts_[cell + side + 1]}, across - left),
        along - near);
}

double LandArea::height(double x, double z, FineGround::Memory& memory) const {
    const auto hill = StartHill::share(x, z);
    const auto hill_height = hill > 0.0 ? hill_.height(x, z) - double{kSeaLevelMetres} : 0.0;
    if (hill == 1.0) {
        return hill_height;
    }
    const auto place = fine_.bent(x, z, memory);
    const auto ground =
        fine_.height(x, z, ground_.at(place.x, place.z), desert(x, z), memory);
    return exact::mix(rivers_.cut(place.x, place.z, ground), hill_height, hill);
}

std::optional<double> LandArea::water(double x, double z, double beyond, double narrowest,
                                      FineGround::Memory& memory) const {
    if (StartHill::share(x, z) > 0.0) {
        return std::nullopt;
    }
    const auto place = fine_.bent(x, z, memory);
    const auto level = rivers_.level_at(place.x, place.z, beyond, narrowest);
    // The last stretch lies in the sea.
    return level && *level > 0.0 ? level : std::nullopt;
}

}  // namespace vw::server
