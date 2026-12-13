#include "PictureUse.hpp"

#include "../Model/Triangle.hpp"

#include <VWScanCore/Pack/PlaceBoard.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>

namespace vw::scan {
namespace {

/// Finer points than this cannot be told apart from 1 m away, as in tools/avatar/packing/textures.py.
constexpr float kFinestMetres = 0.0006F;
/// Files round their numbers.
constexpr float kAlmost = 0.002F;

float length_of(const avatar::Vector3& v) {
    return std::hypot(v.x, v.y, v.z);
}

struct Range {
    std::array<float, 2> low{std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
    std::array<float, 2> high{std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};
    /// Another material uses the same points, so they cannot be moved for this one.
    bool is_shared = false;
};

std::vector<Range> ranges_of(const Model& model) {
    std::vector<Range> ranges(model.materials.size());
    for (const auto& level : model.levels) {
        constexpr auto kNobody = std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> owners(level.points.size(), kNobody);
        for (const auto& part : level.parts) {
            auto& range = ranges[part.material];
            for (std::size_t i = part.first_corner; i < part.first_corner + part.corner_count; ++i) {
                const auto point = level.corners[i];
                if (owners[point] != kNobody && owners[point] != part.material) {
                    range.is_shared = ranges[owners[point]].is_shared = true;
                }
                owners[point] = part.material;
                for (std::size_t axis = 0; axis < 2; ++axis) {
                    range.low[axis] = std::min(range.low[axis], level.picture_places[point][axis]);
                    range.high[axis] = std::max(range.high[axis], level.picture_places[point][axis]);
                }
            }
        }
    }
    return ranges;
}

/// How long one whole picture is on the surface, across and down, on average.
std::array<float, 2> metres_of(const Model::Level& level, std::size_t material) {
    std::array<double, 2> sums{};
    double all = 0;
    for (const auto& part : level.parts) {
        if (part.material != material) {
            continue;
        }
        for (std::size_t i = part.first_corner; i < part.first_corner + part.corner_count; i += 3) {
            const std::array at{level.corners[i], level.corners[i + 1], level.corners[i + 2]};
            const auto a = level.points[at[1]] - level.points[at[0]];
            const auto b = level.points[at[2]] - level.points[at[0]];
            const auto side = [&](std::size_t to, std::size_t axis) {
                return level.picture_places[at[to]][axis] - level.picture_places[at[0]][axis];
            };
            const float turned = side(1, 0) * side(2, 1) - side(2, 0) * side(1, 1);
            const double area = length_of(Triangle{level.points[at[0]], level.points[at[1]], level.points[at[2]]}.outward());
            if (std::abs(turned) < 1e-12F || !(area > 0)) {
                continue;
            }
            all += area;
            sums[0] += area * length_of((a * side(2, 1) - b * side(1, 1)) * (1 / turned));
            sums[1] += area * length_of((b * side(1, 0) - a * side(2, 0)) * (1 / turned));
        }
    }
    return all > 0 ? std::array{static_cast<float>(sums[0] / all), static_cast<float>(sums[1] / all)}
                   : std::array{0.0F, 0.0F};
}

PictureUse use_of(const Range& range) {
    PictureUse use;
    for (std::size_t axis = 0; axis < 2; ++axis) {
        // A part that lies in another repetition of the picture is the same as in the first.
        const float start = range.is_shared ? 0.0F : std::floor(range.low[axis] + kAlmost);
        const float low = range.low[axis] - start;
        const float high = range.high[axis] - start;
        use.repeats = use.repeats || low < -kAlmost || high > 1 + kAlmost;
        if (!range.is_shared) {
            use.cut.first[axis] = range.low[axis];
            use.cut.last[axis] = range.high[axis];
        }
    }
    if (use.repeats) {
        use.cut = {};
    }
    return use;
}

std::uint32_t side_for(float metres, float share, std::uint32_t points) {
    const float seen = metres / kFinestMetres;
    const float there = std::ceil(share * static_cast<float>(points));
    const float wanted = std::clamp(std::min(seen, there), float{PlaceBoard::kSmallest}, float{PlaceBoard::kLargest});
    return std::bit_ceil(static_cast<std::uint32_t>(std::ceil(wanted)));
}

}  // namespace

std::vector<PictureUse> PictureUse::cut_to_used(Model& model) {
    const auto ranges = ranges_of(model);
    std::vector<PictureUse> uses;
    for (std::size_t number = 0; number < ranges.size(); ++number) {
        auto use = use_of(ranges[number]);
        use.metres = model.levels.empty() ? use.metres : metres_of(model.levels.front(), number);
        if (ranges[number].low[0] > ranges[number].high[0]) {
            use = {};  // Nothing has this material.
        }
        for (std::size_t axis = 0; axis < 2; ++axis) {
            // Something as thin as a line still needs a picture.
            use.cut.last[axis] = std::max(use.cut.last[axis], use.cut.first[axis] + 1.0F / 1024);
            use.metres[axis] *= use.cut.last[axis] - use.cut.first[axis];
        }
        uses.push_back(use);
    }
    for (auto& level : model.levels) {
        std::vector<bool> is_moved(level.points.size());
        for (const auto& part : level.parts) {
            const auto& cut = uses[part.material].cut;
            for (std::size_t i = part.first_corner; i < part.first_corner + part.corner_count; ++i) {
                const auto point = level.corners[i];
                for (std::size_t axis = 0; axis < 2 && !is_moved[point]; ++axis) {
                    auto& place = level.picture_places[point][axis];
                    place = (place - cut.first[axis]) / (cut.last[axis] - cut.first[axis]);
                }
                is_moved[point] = true;
            }
        }
    }
    for (auto& use : uses) {
        for (std::size_t axis = 0; axis < 2; ++axis) {
            const float start = std::floor(use.cut.first[axis] + kAlmost);
            use.cut.first[axis] = std::max(use.cut.first[axis] - start, 0.0F);
            use.cut.last[axis] = std::min(use.cut.last[axis] - start, 1.0F);
        }
    }
    return uses;
}

PictureWish PictureUse::wish_for(const Pixels& picture) const {
    return {.width = side_for(metres[0], cut.last[0] - cut.first[0], picture.width),
            .height = side_for(metres[1], cut.last[1] - cut.first[1], picture.height),
            .repeats = repeats};
}

}  // namespace vw::scan
