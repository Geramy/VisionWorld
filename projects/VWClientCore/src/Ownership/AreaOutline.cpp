#include <VWClientCore/Ownership/AreaOutline.hpp>

#include <VWClientCore/Ownership/PlanTiles.hpp>

namespace vw::client {
namespace {

constexpr auto kPerSide = land::Tile::kPerSide;

/// `is_edge` says for each step along a side of `kPerSide` tiles whether the land ends
/// there. Steps that follow each other make one line.
template <typename IsEdge, typename CornerAt>
void add_lines(std::vector<AreaOutline::Line>& lines, const IsEdge& is_edge,
               const CornerAt& corner_at) {
    std::int32_t begin = 0;
    for (std::int32_t step = 0; step <= kPerSide; ++step) {
        if (step < kPerSide && is_edge(step)) {
            continue;
        }
        if (step > begin) {
            lines.push_back({corner_at(begin), corner_at(step)});
        }
        begin = step + 1;
    }
}

}  // namespace

std::vector<AreaOutline::Line> AreaOutline::of(const land::TileSet& tiles) {
    const auto is_inside = [&](std::int32_t x, std::int32_t z) {
        return x >= 0 && z >= 0 && x < kPerSide && z < kPerSide && tiles.contains({.x = x, .z = z});
    };
    const auto corner = [](std::int32_t x, std::int32_t z) {
        return Corner{x * land::Tile::kSizeMetres, z * land::Tile::kSizeMetres};
    };
    std::vector<Line> lines;
    for (std::int32_t side = 0; side <= kPerSide; ++side) {
        add_lines(
            lines, [&](auto step) { return is_inside(step, side - 1) != is_inside(step, side); },
            [&](auto step) { return corner(step, side); });
        add_lines(
            lines, [&](auto step) { return is_inside(side - 1, step) != is_inside(side, step); },
            [&](auto step) { return corner(side, step); });
    }
    return lines;
}

std::vector<AreaOutline::Line> AreaOutline::of(const land::CityPlan& city,
                                               const std::optional<AreaId>& area) {
    if (!area) {
        return of(land::TileSet::whole_city());
    }
    return city.is_claimed() ? of(PlanTiles::of(city, *area)) : std::vector<Line>{};
}

}  // namespace vw::client
