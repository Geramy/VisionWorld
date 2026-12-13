#include <VWNature/Shape/Drainage.hpp>

#include <VWNature/Shape/Neighbours.hpp>

#include <algorithm>
#include <cstddef>
#include <queue>
#include <utility>

namespace vw::nature {
namespace {

/// The least that water falls from one cell to the next, in metres.
constexpr auto kLeastFall = 0.002F;

struct Waiting {
    /// Equal heights go by place, so that the order is the same everywhere.
    bool operator<(const Waiting& other) const {
        return height != other.height ? height > other.height : cell > other.cell;
    }

    float height;
    std::uint32_t cell;
};

/// Makes some ways a little steeper than others, the same from both ends. Otherwise
/// water on even slopes would flow along the lines of the grid.
float lure(std::uint32_t a, std::uint32_t b) {
    auto pair = (std::uint64_t{std::min(a, b)} << 32 | std::max(a, b)) * 0x9E37'79B9'7F4A'7C15U;
    pair = (pair ^ pair >> 32) * 0xBF58'476D'1CE4'E5B9U;
    return 0.45F + 1.1F * static_cast<float>(pair >> 40) * 0x1.0p-24F;
}

}  // namespace

Drainage::Drainage(Relief& relief) {
    if (!find_ways(relief)) {
        fill_hollows(relief);
        find_ways(relief);
    }
    sort_upwards(relief);
    gather_water(relief);
}

void Drainage::fill_hollows(Relief& relief) const {
    auto& heights = relief.heights;
    const Neighbours neighbours{heights.side()};
    std::vector<std::uint8_t> is_seen(heights.size());
    std::vector<Waiting> shore;
    for (std::uint32_t cell = 0; cell < heights.size(); ++cell) {
        if (relief.is_sea[cell] != 0) {
            is_seen[cell] = 1;
            continue;
        }
        auto lowest = Relief::kWall;
        for (std::size_t way = 0; way < Neighbours::kCount; ++way) {
            const auto next = neighbours.of(cell, way);
            if (relief.takes_water(next) && relief.still[next] < lowest) {
                lowest = relief.still[next];
            }
        }
        if (lowest < Relief::kWall) {
            heights[cell] = std::max(heights[cell], lowest + kLeastFall);
            shore.push_back({heights[cell], cell});
            is_seen[cell] = 1;
        }
    }

    std::priority_queue<Waiting> rising{{}, std::move(shore)};
    std::queue<std::uint32_t> hollow;
    while (!rising.empty() || !hollow.empty()) {
        std::uint32_t cell = 0;
        if (hollow.empty()) {
            cell = rising.top().cell;
            rising.pop();
        } else {
            cell = hollow.front();
            hollow.pop();
        }
        for (std::size_t way = 0; way < Neighbours::kCount; ++way) {
            const auto next = neighbours.of(cell, way);
            if (is_seen[next] != 0) {
                continue;
            }
            is_seen[next] = 1;
            const auto lowest = heights[cell] + kLeastFall * lure(cell, next);
            if (heights[next] <= lowest) {
                heights[next] = lowest;
                hollow.push(next);
            } else {
                rising.push({heights[next], next});
            }
        }
    }
}

bool Drainage::find_ways(const Relief& relief) {
    const Neighbours neighbours{relief.heights.side()};
    below_.assign(relief.heights.size(), kNowhere);
    auto has_all = true;
    for (std::uint32_t cell = 0; cell < relief.heights.size(); ++cell) {
        if (relief.is_sea[cell] != 0) {
            continue;
        }
        auto steepest = 0.0F;
        for (std::size_t way = 0; way < Neighbours::kCount; ++way) {
            const auto next = neighbours.of(cell, way);
            const auto fall = relief.heights[cell] - relief.level(next);
            if (fall <= 0.0F) {
                continue;
            }
            const auto slope = (way < 4 ? fall : fall / Neighbours::kDiagonal) * lure(cell, next);
            if (slope > steepest) {
                steepest = slope;
                below_[cell] = next;
            }
        }
        has_all = has_all && below_[cell] != kNowhere;
    }
    return has_all;
}

/// Starts at the sea and follows all water backwards, which takes less than sorting.
void Drainage::sort_upwards(const Relief& relief) {
    std::vector<std::uint32_t> first_above(below_.size() + 1);
    std::size_t land = 0;
    for (const auto below : below_) {
        if (below != kNowhere) {
            ++first_above[below + 1];
            ++land;
        }
    }
    for (std::size_t cell = 1; cell < first_above.size(); ++cell) {
        first_above[cell] += first_above[cell - 1];
    }
    std::vector<std::uint32_t> above(land);
    auto next = first_above;
    for (std::uint32_t cell = 0; cell < below_.size(); ++cell) {
        if (below_[cell] != kNowhere) {
            above[next[below_[cell]]++] = cell;
        }
    }
    upwards_.reserve(land);
    const auto follow = [&](std::uint32_t cell) {
        for (auto i = first_above[cell]; i < first_above[cell + 1]; ++i) {
            upwards_.push_back(above[i]);
        }
    };
    for (std::uint32_t cell = 0; cell < below_.size(); ++cell) {
        if (relief.is_sea[cell] != 0) {
            follow(cell);
        }
    }
    for (std::size_t i = 0; i < upwards_.size(); ++i) {
        follow(upwards_[i]);
    }
}

void Drainage::gather_water(const Relief& relief) {
    const auto cell_area = static_cast<float>(relief.cell_metres * relief.cell_metres);
    water_.assign(relief.heights.size(), 0.0F);
    for (auto place = upwards_.rbegin(); place != upwards_.rend(); ++place) {
        water_[*place] += cell_area * relief.rain[*place];
        water_[below_[*place]] += water_[*place];
    }
}

}  // namespace vw::nature
