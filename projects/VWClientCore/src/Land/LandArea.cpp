#include <VWClientCore/Land/LandArea.hpp>

#include <VWShared/Terrain/LandSpot.hpp>

namespace vw::client {
namespace {

/// Measured over this way, so that the steps in which places are written down do not count.
constexpr double kWay = 16.0;

/// Where a direction away from the globe's centre leads in the scene, `height` metres above 0.
double seen_height(const Scene& scene, const globe::Vector& in_scene, double height) {
    const auto up = scene.frame().at(in_scene).up();
    return scene.frame().from(globe::Place::above(up, height)).y;
}

}  // namespace

LandArea::LandArea(const TerrainMap& land, const Scene& scene, std::int32_t column, std::int32_t row)
    : column_(column), row_(row) {
    const auto x = (static_cast<double>(column) + 0.5) * double{kMetres};
    const auto z = (static_cast<double>(row) + 0.5) * double{kMetres};
    const auto place = [&](double y) { return position_of(scene.frame().at({x, y, z})); };
    const auto about = land.height_at(place(0.0));
    if (!about) {
        return;
    }
    const auto y = seen_height(scene, {x, 0.0, z}, double{*about});
    const auto piece = LandSpot::at(place(y)).piece;
    middle_ = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};

    const auto spot_at = [&](double right, double up, double back) {
        return piece.spot_of(scene.frame().at({x + right, y + up, z + back}).from_centre());
    };
    const auto here = spot_at(0.0, 0.0, 0.0);
    spot_ = {static_cast<float>(here.column), static_cast<float>(here.row)};
    // Further than the nearer side nobody asks this area.
    const auto is_low = [](double along) { return along < double{kCells} / 2; };
    beside_ = {is_low(here.column) ? -kCells : kCells, is_low(here.row) ? -kCells : kCells};
    for (std::size_t i = 0; i < chunks_.size(); ++i) {
        auto its = piece;
        its.column += i % 2 == 0 ? 0U : is_low(here.column) ? ~0U : 1U;
        its.row += i / 2 == 0 ? 0U : is_low(here.row) ? ~0U : 1U;
        // The map keeps it alive.
        chunks_[i] = its.is_valid() ? land.find(its).get() : nullptr;
    }
    const auto each_metre = [&](double right, double up, double back) -> Spot {
        const auto there = spot_at(right * kWay, up * kWay, back * kWay);
        const auto before = spot_at(-right * kWay, -up * kWay, -back * kWay);
        return {static_cast<float>((there.column - before.column) / (2.0 * kWay)),
                static_cast<float>((there.row - before.row) / (2.0 * kWay))};
    };
    east_ = each_metre(1.0, 0.0, 0.0);
    up_ = each_metre(0.0, 1.0, 0.0);
    south_ = each_metre(0.0, 0.0, 1.0);

    const auto sea_at = [&](double right, double back) {
        return seen_height(scene, {x + right, y, z + back}, 0.0);
    };
    sea_ = static_cast<float>(sea_at(0.0, 0.0));
    sea_rises_x_ = static_cast<float>((sea_at(kWay, 0.0) - sea_at(-kWay, 0.0)) / (2.0 * kWay));
    sea_rises_z_ = static_cast<float>((sea_at(0.0, kWay) - sea_at(0.0, -kWay)) / (2.0 * kWay));
    constexpr double kHigh = 1'000.0;
    upright_ = static_cast<float>((seen_height(scene, {x, y, z}, kHigh) - sea_at(0.0, 0.0)) / kHigh);
}

}  // namespace vw::client
