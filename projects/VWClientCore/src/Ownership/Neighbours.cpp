#include <VWClientCore/Ownership/Neighbours.hpp>

#include <algorithm>
#include <array>
#include <map>

namespace vw::client {
namespace {

struct Step {
    Neighbours::Side side;
    std::int32_t x;
    std::int32_t z;
};

constexpr std::array<Step, 4> kSteps{{{Neighbours::Side::North, 0, -1},
                                      {Neighbours::Side::East, 1, 0},
                                      {Neighbours::Side::South, 0, 1},
                                      {Neighbours::Side::West, -1, 0}}};

bool is_in_city(const land::Tile& tile) {
    return tile.x >= 0 && tile.z >= 0 && tile.x < land::Tile::kPerSide &&
           tile.z < land::Tile::kPerSide;
}

}  // namespace

std::vector<Neighbours::One> Neighbours::to_join(const land::CityPlan& city, AreaId area) {
    if (!city.is_claimed()) {
        return {};
    }
    // How many tiles long the common border is, on each side.
    std::map<AreaId, std::array<int, kSteps.size()>> borders;
    for (std::size_t index = 0; index < land::Tile::kPerCity; ++index) {
        const land::Tile tile{.x = static_cast<std::int32_t>(index % land::Tile::kPerSide),
                              .z = static_cast<std::int32_t>(index / land::Tile::kPerSide)};
        const auto& own = city.at(tile);
        if (own.id != area) {
            continue;
        }
        for (std::size_t i = 0; i < kSteps.size(); ++i) {
            const land::Tile beside{.x = tile.x + kSteps[i].x, .z = tile.z + kSteps[i].z};
            if (!is_in_city(beside)) {
                continue;
            }
            const auto& other = city.at(beside);
            if (other.id != area && other.owner == own.owner && other.is_road == own.is_road) {
                ++borders[other.id][i];
            }
        }
    }
    std::vector<One> neighbours;
    for (const auto& [other, lengths] : borders) {
        const auto longest = std::ranges::max_element(lengths) - lengths.begin();
        neighbours.push_back({other, kSteps[static_cast<std::size_t>(longest)].side});
    }
    return neighbours;
}

}  // namespace vw::client
