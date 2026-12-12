#include <VWServer/Nature/ReliefMaker.hpp>

#include <VWServer/Nature/CubicWeights.hpp>
#include <VWServer/Nature/ExactMath.hpp>
#include <VWServer/Nature/WaterWear.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::server {
namespace {

struct Round {
    double cell_metres;
    int steps;
    float time;
};

constexpr std::array<Round, 3> kRounds{
    {{ReliefMaker::kCoarsestMetres, 30, 0.25F}, {64.0, 10, 0.15F}, {ReliefMaker::kFinestMetres, 6, 0.12F}}};

/// A value between the four around it. `x` and `z` are in cells.
double between(const Grid<double>& grid, double x, double z) {
    const auto last = static_cast<double>(grid.side() - 2);
    const auto left = std::clamp(std::floor(x), 0.0, last);
    const auto near = std::clamp(std::floor(z), 0.0, last);
    const auto cell = grid.index(static_cast<std::size_t>(left), static_cast<std::size_t>(near));
    const auto side = grid.side();
    return exact::mix(exact::mix(grid[cell], grid[cell + 1], x - left),
                      exact::mix(grid[cell + side], grid[cell + side + 1], x - left), z - near);
}

}  // namespace

ReliefMaker::ReliefMaker(const LandPlan& plan, const StartHill& hill, const LandAreaId& id)
    : plan_(plan), hill_(hill), id_(id) {
    const auto area = plan.areas().area(id);
    const auto reach = area.radius + LandAreas::kBend;
    corner_x_ = std::floor((area.x - reach) / kCoarsestMetres) * kCoarsestMetres;
    corner_z_ = std::floor((area.z - reach) / kCoarsestMetres) * kCoarsestMetres;
    side_ = static_cast<std::size_t>(2.0 * reach / kCoarsestMetres) + 3;
}

std::optional<Relief> ReliefMaker::make(const std::atomic<bool>& should_stop) {
    read_plan();
    std::optional<Relief> relief;
    for (const auto& round : kRounds) {
        const auto finer = static_cast<std::size_t>(kCoarsestMetres / round.cell_metres);
        Relief next{round.cell_metres, corner_x_, corner_z_, (side_ - 1) * finer + 1};
        lay_out(next);
        for (std::size_t cell = 0; relief && cell < next.heights.size(); ++cell) {
            if (next.is_sea[cell] == 0 && next.softness[cell] > 0.0F) {
                const auto side = next.heights.side();
                const auto before =
                    worn_before(*relief, static_cast<double>(cell % side) * 0.5,
                                static_cast<double>(cell / side) * 0.5);
                next.heights[cell] = static_cast<float>(std::max(0.01, before));
            }
        }
        for (auto i = 0; i < round.steps; ++i) {
            if (should_stop) {
                return std::nullopt;
            }
            WaterWear::wear(next, 1, round.time);
        }
        relief = std::move(next);
    }
    return relief;
}

void ReliefMaker::read_plan() {
    lie_ = rise_ = softness_ = rain_ = Grid<double>{side_};
    for (std::size_t j = 0; j < side_; ++j) {
        for (std::size_t i = 0; i < side_; ++i) {
            const auto x = corner_x_ + static_cast<double>(i) * kCoarsestMetres;
            const auto z = corner_z_ + static_cast<double>(j) * kCoarsestMetres;
            const auto cell = lie_.index(i, j);
            lie_[cell] = plan_.lie(x, z);
            if (lie_[cell] > 0.0 && plan_.areas().at(x, z).area.id != id_) {
                lie_[cell] = -1.0;
            }
            if (lie_[cell] > -0.4) {
                rise_[cell] = plan_.rise(x, z, lie_[cell]);
                softness_[cell] = plan_.softness(x, z);
                rain_[cell] = plan_.rain(x, z);
            }
        }
    }
}

void ReliefMaker::lay_out(Relief& relief) const {
    const auto side = relief.heights.side();
    const auto share = relief.cell_metres / kCoarsestMetres;
    for (std::size_t j = 0; j < side; ++j) {
        for (std::size_t i = 0; i < side; ++i) {
            const auto x = static_cast<double>(i) * share;
            const auto z = static_cast<double>(j) * share;
            const auto cell = relief.heights.index(i, j);
            const auto lie = lie_at(x, z, relief);
            const auto is_edge = i == 0 || j == 0 || i + 1 == side || j + 1 == side;
            if (lie <= 0.0 || is_edge) {
                relief.heights[cell] = static_cast<float>(LandPlan::sea_bed(std::min(lie, 0.0)));
                continue;
            }
            relief.is_sea[cell] = 0;
            const auto place_x = corner_x_ + x * kCoarsestMetres;
            const auto place_z = corner_z_ + z * kCoarsestMetres;
            if (StartHill::share(place_x, place_z) > 0.0) {
                relief.heights[cell] = start_height(place_x, place_z);
                relief.softness[cell] = 0.0F;
                continue;
            }
            relief.heights[cell] = static_cast<float>(
                4.0 + 12.0 * lie + 3.0 * plan_.noise().wave(x / 3.0, z / 3.0, 500));
            relief.rise[cell] = static_cast<float>(between(rise_, x, z));
            relief.softness[cell] = static_cast<float>(std::max(0.2, between(softness_, x, z)));
            relief.rain[cell] = static_cast<float>(between(rain_, x, z));
        }
    }
}

/// Only near a coast is it worth asking the plan again.
double ReliefMaker::lie_at(double x, double z, const Relief& relief) const {
    if (relief.cell_metres == kCoarsestMetres) {
        return lie_[lie_.index(static_cast<std::size_t>(x), static_cast<std::size_t>(z))];
    }
    const auto left = std::min(static_cast<std::size_t>(x), side_ - 2);
    const auto near = std::min(static_cast<std::size_t>(z), side_ - 2);
    const auto cell = lie_.index(left, near);
    const auto [lowest, highest] =
        std::minmax({lie_[cell], lie_[cell + 1], lie_[cell + side_], lie_[cell + side_ + 1]});
    constexpr auto kSure = 0.17;
    if (lowest > kSure || highest < -kSure) {
        return between(lie_, x, z);
    }
    return plan_.lie(corner_x_ + x * kCoarsestMetres, corner_z_ + z * kCoarsestMetres);
}

float ReliefMaker::start_height(double x, double z) const {
    return static_cast<float>(std::max(1.0, hill_.height(x, z) - double{kSeaLevelMetres}));
}

double ReliefMaker::worn_before(const Relief& coarse, double x, double z) {
    const auto left = static_cast<std::size_t>(x);
    const auto near = static_cast<std::size_t>(z);
    const auto side = coarse.heights.side();
    if (left < 1 || near < 1 || left + 2 >= side || near + 2 >= side) {
        return 0.0;
    }
    const auto columns = CubicWeights::at(x - std::floor(x));
    const auto rows = CubicWeights::at(z - std::floor(z));
    auto sum = 0.0;
    for (std::size_t j = 0; j < 4; ++j) {
        for (std::size_t i = 0; i < 4; ++i) {
            const auto cell = static_cast<std::uint32_t>(coarse.heights.index(left - 1 + i, near - 1 + j));
            sum += columns.values[i] * rows.values[j] * double{coarse.level(cell)};
        }
    }
    return sum;
}

}  // namespace vw::server
