#include "CatchmentMaker.hpp"

#include "Beaches.hpp"
#include "Resistance.hpp"
#include "Steepness.hpp"
#include "StillWear.hpp"
#include "Valleys.hpp"

#include <VWNature/Planet/Catchment.hpp>
#include <VWNature/Shape/RiverCourse.hpp>
#include <VWNature/Shape/ExactMath.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace vw::nature {
namespace {

constexpr auto kCoarse = AreaBorder::kStride;

struct Round {
    std::size_t stride;
    int steps;
    float speed;
};
constexpr std::array<Round, 3> kRounds{{{4, 24, 0.15F}, {2, 8, 0.5F}, {1, 5, 1.0F}}};

/// Beyond the border so much ground is laid out all the same, for the smooth blend.
constexpr auto kBeyond = 140.0;
/// So close to the border the ground stays as it was.
constexpr auto kUntouched = 50.0;

globe::Vector middle_of(const Rings& rings, const std::vector<std::uint32_t>& cells) {
    globe::Vector sum;
    for (const auto cell : cells) {
        sum = sum + rings.direction_of(cell);
    }
    return sum.normalized();
}

}  // namespace

CatchmentMaker::CatchmentMaker(const PlanetPlan& plan, const Channels& channels, const PlanSurface& surface,
                               std::uint32_t area, double cell_metres)
    : plan_(plan),
      channels_(channels),
      surface_(surface),
      area_(area),
      cell_metres_(cell_metres),
      cells_(channels.cells_of(area)),
      map_(middle_of(plan.rings, cells_), surface.noise()) {
    auto left = 1.0e9;
    auto right = -1.0e9;
    auto near = 1.0e9;
    auto far = -1.0e9;
    for (const auto cell : cells_) {
        const auto place = map_.place_of(surface.unbent(plan.rings.direction_of(cell)));
        left = std::min(left, place.x);
        right = std::max(right, place.x);
        near = std::min(near, place.z);
        far = std::max(far, place.z);
    }
    const auto around = 1.3 * surface.plan_cell_metres();
    const auto step = cell_metres_ * static_cast<double>(kCoarse);
    corner_x_ = std::floor((left - around) / step) * step;
    corner_z_ = std::floor((near - around) / step) * step;
    const auto wide = std::max(right + around - corner_x_, far + around - corner_z_);
    side_ = (static_cast<std::size_t>(wide / step) + 2) * kCoarse + 1;
    courses_ = ChannelCourse{plan, channels, surface}.draw(cells_, map_, corner_x_, corner_z_);
}

void CatchmentMaker::lay_out() {
    directions_ = map_.directions(corner_x_, corner_z_, side_, cell_metres_);
    steepest_ = Steepness::lay_out(surface_, directions_);
    border_.emplace(plan_.rings, channels_, surface_, area_, side_, cell_metres_);
    border_->lay_out([this](std::size_t x, std::size_t z) { return direction_at(x, z); });
    planned_ = Grid<float>{side_, Relief::kWall};
    still_ = Grid<float>{side_};
    for (std::size_t z = 0; z < side_; ++z) {
        for (std::size_t x = 0; x < side_; ++x) {
            if (static_cast<double>(border_->at(x, z)) > -kBeyond) {
                const auto spot = surface_.spot(direction_at(x, z), cell_metres_);
                planned_[planned_.index(x, z)] = static_cast<float>(spot.ground);
                still_[still_.index(x, z)] = static_cast<float>(spot.still);
            }
        }
    }
}

void CatchmentMaker::add_humps() {
    constexpr auto kLongest = 1'100.0;
    for (std::size_t z = 1; z + 1 < side_; ++z) {
        for (std::size_t x = 1; x + 1 < side_; ++x) {
            const auto cell = ground_.index(x, z);
            const auto up = ground_[cell + side_];
            const auto down = ground_[cell - side_];
            const auto right = ground_[cell + 1];
            const auto left = ground_[cell - 1];
            if (ground_[cell] <= still_[cell] || std::max({ground_[cell], up, down, left, right}) >= Relief::kWall) {
                continue;
            }
            const auto slope = exact::length(double{right - left}, double{up - down}) / (2.0 * cell_metres_);
            const auto direction = direction_at(x, z);
            const auto point = direction * (globe::Ball::kRadiusMetres / kLongest);
            const auto high = kLongest * (0.004 + 0.42 * std::min(slope, 0.5));
            const auto hump = high * surface_.noise().waves(point, 4, 0.55, 1'200);
            worn_ground_[cell] = static_cast<float>(std::max(0.2 + double{still_[cell]}, double{ground_[cell]} + hump));
        }
    }
}

Relief CatchmentMaker::relief_of(std::size_t stride) const {
    const auto side = (side_ - 1) / stride + 1;
    Relief relief{cell_metres_ * static_cast<double>(stride), corner_x_, corner_z_, side};
    for (std::size_t z = 0; z < side; ++z) {
        for (std::size_t x = 0; x < side; ++x) {
            const auto cell = relief.heights.index(x, z);
            const auto ground = worn_ground_[ground_.index(x * stride, z * stride)];
            const auto is_edge = x == 0 || z == 0 || x + 1 == side || z + 1 == side;
            relief.heights[cell] = ground;
            if (is_edge || border_->at(x * stride, z * stride) <= 0.0F) {
                relief.still[cell] = Relief::kWall;
            } else {
                relief.still[cell] = still_[ground_.index(x * stride, z * stride)];
                relief.is_sea[cell] = ground <= relief.still[cell] ? 1 : 0;
            }
        }
    }
    set_channels(relief);
    return relief;
}

void CatchmentMaker::set_channels(Relief& relief) const {
    const auto side = relief.heights.side();
    const auto set = [&](double x, double z, float level) {
        const auto column = static_cast<std::int64_t>(std::floor(x / relief.cell_metres + 0.5));
        const auto row = static_cast<std::int64_t>(std::floor(z / relief.cell_metres + 0.5));
        if (column < 1 || row < 1 || column + 1 >= static_cast<std::int64_t>(side) || row + 1 >= static_cast<std::int64_t>(side)) {
            return;
        }
        const auto cell = relief.heights.index(static_cast<std::size_t>(column), static_cast<std::size_t>(row));
        if (relief.is_sea[cell] != 0 && (relief.still[cell] <= level || relief.still[cell] == Relief::kWall)) {
            return;
        }
        relief.is_sea[cell] = 1;
        relief.still[cell] = level;
        relief.heights[cell] = level;
    };
    for (const auto& reach : courses_) {
        const auto wide = double{reach.half_width};
        const auto steps = 2 + static_cast<int>(std::abs(reach.next_x - reach.x) + std::abs(reach.next_z - reach.z)) / 16;
        for (auto i = 0; i <= steps; ++i) {
            const auto share = static_cast<double>(i) / steps;
            const auto x = exact::mix(double{reach.x}, double{reach.next_x}, share);
            const auto z = exact::mix(double{reach.z}, double{reach.next_z}, share);
            const auto level = static_cast<float>(exact::mix(double{reach.level}, double{reach.next_level}, share));
            const auto around = static_cast<int>(wide / relief.cell_metres);
            for (auto j = -around; j <= around; ++j) {
                for (auto k = -around; k <= around; ++k) {
                    if (static_cast<double>(j * j + k * k) * relief.cell_metres * relief.cell_metres <= wide * wide) {
                        set(x + j * relief.cell_metres, z + k * relief.cell_metres, level);
                    }
                }
            }
        }
    }
}

void CatchmentMaker::keep_ridges() {
    lowest_ = ground_;
    for (std::size_t cell = 0; cell < lowest_.size(); ++cell) {
        const auto metres = static_cast<double>(border_->at(cell % side_, cell / side_));
        lowest_[cell] -= 1.2F * steepest_[cell] * static_cast<float>(std::max(0.0, metres - kUntouched));
    }
}

std::optional<Relief> CatchmentMaker::make(const std::atomic<bool>& should_stop) {
    lay_out();
    ground_ = Valleys::draw(planned_, still_, steepest_, cell_metres_, courses_);
    worn_ground_ = ground_;
    add_humps();
    keep_ridges();
    std::optional<Relief> relief;
    for (const auto& round : kRounds) {
        auto next = relief_of(round.stride);
        if (relief) {
            StillWear::take_over(*relief, next);
        } else {
            StillWear::find_ways(next, Resistance::lay_out(surface_.noise(), directions_, round.stride));
        }
        for (auto i = 0; i < round.steps; ++i) {
            if (should_stop) {
                return std::nullopt;
            }
            StillWear::wear(next, {worn_ground_, steepest_, lowest_}, round.speed);
        }
        relief = std::move(next);
    }
    return relief;
}

Grid<float> CatchmentMaker::settle(Relief& relief) const {
    auto worn = ground_;
    for (std::size_t cell = 0; cell < worn.size(); ++cell) {
        if (relief.is_sea[cell] == 0) {
            worn[cell] = relief.heights[cell];
        }
    }
    Beaches::lay(worn, cell_metres_);
    Grid<float> change{side_};
    for (std::size_t cell = 0; cell < change.size(); ++cell) {
        if (planned_[cell] >= Relief::kWall) {
            continue;
        }
        const auto metres = static_cast<double>(border_->at(cell % side_, cell / side_));
        const auto share = static_cast<float>(exact::step(kUntouched, 260.0, metres));
        const auto higher = ground_[cell] + share * std::max(0.0F, worn[cell] - ground_[cell]);
        const auto height = std::max(std::min(higher, worn[cell]), lowest_[cell]);
        change[cell] = height - planned_[cell];
        if (relief.is_sea[cell] == 0) {
            // Or streams would cut slits down to where the ground lay before.
            relief.heights[cell] = height;
        }
    }
    return change;
}

std::vector<Rivers::Reach> CatchmentMaker::rivers(const Relief& relief, const Drainage& drainage) const {
    // Closer to the border a bed would be missing on the other side.
    constexpr auto kAway = 80.0F;
    std::vector<std::uint8_t> is_dry(relief.heights.size(), 0);
    for (const auto cell : drainage.upwards()) {
        // Without the stream below, what comes from above would end nowhere.
        is_dry[cell] = border_->at(cell % side_, cell / side_) > kAway ? is_dry[drainage.below(cell)] : 1;
    }
    auto rivers = courses_;
    const auto streams = RiverCourse{relief, drainage, std::move(is_dry)}.draw();
    rivers.insert(rivers.end(), streams.begin(), streams.end());
    return rivers;
}

}  // namespace vw::nature
