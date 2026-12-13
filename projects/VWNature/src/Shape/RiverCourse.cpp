#include <VWNature/Shape/RiverCourse.hpp>

#include <VWNature/Land/LandNoise.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <utility>

namespace vw::nature {
namespace {

constexpr auto kSquareKilometre = 1'000'000.0F;
constexpr auto kLeastWater = 0.5F * kSquareKilometre;
/// How far a river strays from the middle of its cell, in cells.
constexpr auto kStray = 0.6F;
/// Straight stretches for each bend.
constexpr int kStretches = 4;

}  // namespace

RiverCourse::RiverCourse(const Relief& relief, const Drainage& drainage, std::vector<std::uint8_t> is_dry)
    : relief_(relief), drainage_(drainage), is_dry_(std::move(is_dry)) {}

bool RiverCourse::is_river(std::uint32_t cell) const {
    return relief_.is_sea[cell] == 0 && drainage_.water(cell) >= kLeastWater && (is_dry_.empty() || is_dry_[cell] == 0);
}

RiverCourse::Point RiverCourse::at(std::uint32_t cell) const {
    const auto side = static_cast<std::uint32_t>(relief_.heights.side());
    const auto bits = LandNoise::mixed(cell);
    const auto stray = [](std::uint64_t value) {
        return kStray * (static_cast<float>(value & 0xFFFF) / 65'536.0F - 0.5F);
    };
    const auto metres = static_cast<float>(relief_.cell_metres);
    const auto size = std::sqrt(drainage_.water(cell) / kSquareKilometre);
    // More water digs deeper, so the level falls even where the land does not.
    return {.x = (static_cast<float>(cell % side) + stray(bits)) * metres,
            .z = (static_cast<float>(cell / side) + stray(bits >> 16)) * metres,
            .level = relief_.heights[cell] - 0.8F - 0.6F * size,
            .half_width = std::min(1.0F + 2.8F * size, 42.0F)};
}

RiverCourse::Point RiverCourse::between(const Point& a, const Point& b, float share) {
    const auto mix = [share](float from, float to) { return from + (to - from) * share; };
    return {mix(a.x, b.x), mix(a.z, b.z), mix(a.level, b.level), mix(a.half_width, b.half_width)};
}

std::vector<std::uint32_t> RiverCourse::largest_above() const {
    std::vector<std::uint32_t> largest(relief_.heights.size());
    std::iota(largest.begin(), largest.end(), 0U);
    for (const auto cell : drainage_.upwards()) {
        if (!is_river(cell)) {
            continue;
        }
        auto& best = largest[drainage_.below(cell)];
        if (best == drainage_.below(cell) || drainage_.water(cell) > drainage_.water(best)) {
            best = cell;
        }
    }
    return largest;
}

std::vector<Rivers::Reach> RiverCourse::draw() const {
    const auto largest = largest_above();
    std::vector<Rivers::Reach> reaches;
    const auto add = [&](const Point& from, const Point& to) {
        reaches.push_back({from.x, from.z, to.x, to.z, from.level, std::min(from.level, to.level),
                           from.half_width, to.half_width});
    };
    for (const auto cell : drainage_.upwards()) {
        if (!is_river(cell)) {
            continue;
        }
        const auto below = drainage_.below(cell);
        const auto here = at(cell);
        auto next = at(below);
        const auto ends_in_sea = relief_.is_sea[below] != 0;
        if (ends_in_sea) {
            next.level = std::min(here.level, relief_.heights[below]);
            next.half_width = here.half_width;
        }
        const auto source = between(at(largest[cell]), here, largest[cell] == cell ? 0.0F : 0.5F);
        const auto end = between(here, next, ends_in_sea ? 1.0F : 0.5F);
        const auto bend = [&](float share) {
            return between(between(source, here, share), between(here, end, share), share);
        };
        for (auto i = 0; i < kStretches; ++i) {
            constexpr auto kStep = 1.0F / static_cast<float>(kStretches);
            add(bend(static_cast<float>(i) * kStep), bend(static_cast<float>(i + 1) * kStep));
        }
        if (!ends_in_sea && largest[below] != cell) {
            const auto main = at(largest[below]);
            const auto beyond = drainage_.below(below);
            const auto after = relief_.is_sea[beyond] != 0 ? next : at(beyond);
            const auto middle = between(between(between(main, next, 0.5F), next, 0.5F),
                                        between(next, between(next, after, 0.5F), 0.5F), 0.5F);
            auto mouth = middle;
            mouth.half_width = here.half_width;
            add(end, mouth);
        }
    }
    return reaches;
}

}  // namespace vw::nature
