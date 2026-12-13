#include <VWNature/Planet/ChannelCourse.hpp>

#include <VWNature/Shape/ExactMath.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>

namespace vw::nature {
namespace {

/// Straight stretches from one cell to the next, about 50 metres each.
constexpr auto kStretches = 48;
/// How exactly the place is found where a river meets the sea.
constexpr auto kCoastMetres = 32.0;
/// Metres from one bend to the next.
constexpr auto kShortestWave = 60.0;
constexpr auto kLongestWave = 7'000.0;
/// Half the width in metres.
constexpr auto kLeastForIslands = 35.0;

}  // namespace

globe::Vector ChannelCourse::place_at(std::uint32_t cell) const {
    const auto& rings = plan_.rings;
    const auto above = channels_.above(cell);
    if (!above || !channels_.is_land(cell)) {
        return rings.direction_of(cell);
    }
    return (rings.direction_of(cell) * 2.0 + rings.direction_of(*above) +
            rings.direction_of(channels_.below(cell))) * 0.25;
}

globe::Vector ChannelCourse::way_at(std::uint32_t cell) const {
    const auto above = channels_.above(cell);
    const auto next = place_at(channels_.below(cell));
    return above ? (next - place_at(*above)) * 0.5 : next - place_at(cell);
}

std::vector<Rivers::Reach> ChannelCourse::draw(const std::vector<std::uint32_t>& cells, const WindingMap& map,
                                               double corner_x, double corner_z) const {
    const auto keep_one_of_each = [](std::vector<std::uint32_t>& found) {
        std::sort(found.begin(), found.end());
        found.erase(std::unique(found.begin(), found.end()), found.end());
    };
    // Two steps, as one only reaches the next ring to the north and south.
    auto around = cells;
    for (auto step = 0; step < 2; ++step) {
        for (std::size_t i = 0, count = around.size(); i < count; ++i) {
            plan_.rings.for_each_beside(around[i], 1, [&](std::uint32_t other) { around.push_back(other); });
        }
        keep_one_of_each(around);
    }
    std::vector<std::uint32_t> starts;
    std::copy_if(around.begin(), around.end(), std::back_inserter(starts),
                 [&](std::uint32_t cell) { return channels_.is_channel(cell); });
    // What flows into these can come close to the border too.
    for (std::size_t i = 0, count = starts.size(); i < count; ++i) {
        plan_.rings.for_each_beside(starts[i], 3, [&, cell = starts[i]](std::uint32_t other) {
            if (channels_.is_channel(other) && channels_.below(other) == cell) {
                starts.push_back(other);
            }
        });
    }
    keep_one_of_each(starts);

    std::vector<Rivers::Reach> reaches;
    for (const auto cell : starts) {
        add(cell, map, corner_x, corner_z, reaches);
    }
    return reaches;
}

void ChannelCourse::add(std::uint32_t cell, const WindingMap& map, double corner_x, double corner_z,
                        std::vector<Rivers::Reach>& reaches) const {
    const auto below = channels_.below(cell);
    const auto ends_in_sea = !channels_.is_land(below);
    const auto from = place_at(cell);
    const auto to = place_at(below);
    const auto way_from = way_at(cell);
    const auto way_to = ends_in_sea ? to - from : way_at(below);

    std::vector<globe::Vector> course;
    for (auto i = 0; i <= kStretches; ++i) {
        const auto t = static_cast<double>(i) / kStretches;
        const auto u = 1.0 - t;
        const auto planned = from * (u * u * (1.0 + 2.0 * t)) + to * (t * t * (1.0 + 2.0 * u)) +
                             way_from * (t * u * u) - way_to * (t * t * u);
        course.push_back(surface_.unbent(planned.normalized()));
        if (ends_in_sea && i > 0 && surface_.height(course.back(), kCoastMetres) <= 0.0) {
            break;
        }
    }

    const auto level = channels_.level(cell);
    const auto next_level = ends_in_sea ? 0.0 : std::min(level, channels_.level(below));
    const auto width = Channels::half_width(channels_.water(cell));
    const auto next_width = ends_in_sea ? width : std::max(width, Channels::half_width(channels_.water(below)));
    const auto begins = !channels_.above(cell);
    std::vector<Passage> passages;
    for (std::size_t i = 0; i < course.size(); ++i) {
        const auto t = static_cast<double>(i) / static_cast<double>(course.size() - 1);
        auto wide = exact::mix(width, next_width, t);
        if (begins) {
            wide *= exact::mix(0.2, 1.0, exact::step(0.0, 1.0, t));
        }
        if (ends_in_sea) {
            // The tide washes a wide mouth.
            wide *= 1.0 + std::min(1.4, 0.02 * width) * exact::step(0.75, 1.0, t);
        }
        passages.push_back(passage(course[i], wide, exact::mix(level, next_level, t)));
    }
    const auto place_of = [&](std::size_t i, double side) {
        const auto before = map.place_of(course[i > 0 ? i - 1 : i]);
        const auto after = map.place_of(course[std::min(i + 1, course.size() - 1)]);
        const auto across = (passages[i].bend + side * passages[i].apart) /
                            std::max(1.0e-3, exact::length(after.x - before.x, after.z - before.z));
        const auto place = map.place_of(course[i]);
        return LocalMap::Place{place.x - (after.z - before.z) * across - corner_x,
                               place.z + (after.x - before.x) * across - corner_z};
    };
    for (std::size_t i = 1; i < course.size(); ++i) {
        const auto& before = passages[i - 1];
        const auto& here = passages[i];
        const auto parts = before.apart > 0.0 || here.apart > 0.0;
        for (const auto side : {1.0, -1.0}) {
            if (side < 0.0 && !parts) {
                break;
            }
            const auto start = place_of(i - 1, side);
            const auto end = place_of(i, side);
            reaches.push_back({static_cast<float>(start.x), static_cast<float>(start.z),
                               static_cast<float>(end.x), static_cast<float>(end.z),
                               static_cast<float>(before.level), static_cast<float>(here.level),
                               static_cast<float>(before.half_width), static_cast<float>(here.half_width)});
        }
    }
}

ChannelCourse::Passage ChannelCourse::passage(const globe::Vector& direction, double half_width, double level) const {
    // Shallows, narrows, islands and bends are as long as the river is wide. The lengths of
    // the waves themselves have to be the same everywhere, or they would not hang together.
    Passage passage{level, half_width, 0.0, 0.0};
    auto uneven = 0.0;
    auto island = 0.0;
    auto layer = std::uint64_t{1'300};
    for (auto length = kShortestWave; length <= kLongestWave; length *= 2.0, layer += 10) {
        const auto fits = exact::step(5.0, 12.0, length / half_width) * (1.0 - exact::step(18.0, 45.0, length / half_width));
        if (fits > 0.0) {
            const auto point = direction * (globe::Ball::kRadiusMetres / length);
            uneven += fits * surface_.noise().wave(point * 1.7, layer);
            island += fits * surface_.noise().wave(point * 1.3, layer + 1);
            passage.bend += 0.17 * fits * length * surface_.noise().wave(point, layer + 2);
        }
    }
    passage.half_width *= std::clamp(1.0 + 0.5 * uneven, 0.6, 1.6);
    if (half_width > kLeastForIslands) {
        // Goes around an island with an arm on each side.
        const auto share = exact::step(0.25, 0.6, island);
        passage.apart = share * 1.05 * half_width;
        passage.half_width *= 1.0 - 0.45 * share;
    }
    return passage;
}

}  // namespace vw::nature
