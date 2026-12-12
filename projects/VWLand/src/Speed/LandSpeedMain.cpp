#include <VWLand/Areas/LandRules.hpp>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

namespace vw::land {
namespace {

constexpr std::int32_t kCitiesPerSide = 64;
constexpr std::size_t kQuestions = 1U << 20U;

/// 4096 cities; every fourth is cut into 1024 parcels of 32 m, the most there can be.
void fill(LandMap& map, IdSource& ids) {
    std::uint64_t person = 0;
    for (std::int32_t z = 0; z < kCitiesPerSide; ++z) {
        for (std::int32_t x = 0; x < kCitiesPerSide; ++x) {
            const CityPlace place{.x = x - kCitiesPerSide / 2, .z = z - kCitiesPerSide / 2};
            const auto city = ids.take<AreaId>();
            AreaChanges changes;
            changes.cities.put.push_back({city, place, "City", PersonId{++person}, {}});
            const auto step = (x + z) % 4 == 0 ? 2 : Tile::kPerSide;
            for (std::int32_t low_z = 0; low_z < Tile::kPerSide; low_z += step) {
                for (std::int32_t low_x = 0; low_x < Tile::kPerSide; low_x += step) {
                    const auto id = low_x + low_z == 0 ? city : ids.take<AreaId>();
                    changes.areas.put.push_back(
                        {.id = id,
                         .city = city,
                         .place = place,
                         .owner = PersonId{person},
                         .tiles = TileSet::rectangle({low_x, low_z}, step, step),
                         .offer = {}});
                }
            }
            map.apply(changes);
        }
    }
}

/// Spread over a little more than the claimed land, so the processor cannot guess.
std::vector<wire::WorldPosition> random_positions() {
    std::mt19937 random{1};
    std::uniform_int_distribution sector{-kCitiesPerSide / 2 - 1, kCitiesPerSide / 2};
    std::uniform_real_distribution metres{0.0F, 1023.9F};
    std::vector<wire::WorldPosition> positions;
    positions.reserve(kQuestions);
    for (std::size_t i = 0; i < kQuestions; ++i) {
        positions.emplace_back(sector(random), sector(random),
                               wire::Vec3{metres(random), 0.0F, metres(random)});
    }
    return positions;
}

/// `ask` answers one question with a number, which keeps the work from being left out.
template <typename Ask>
void measure(const char* what, const std::vector<wire::WorldPosition>& positions, Ask&& ask) {
    std::uint64_t sum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const auto& position : positions) {
        sum += ask(position);
    }
    const std::chrono::duration<double, std::nano> took = std::chrono::steady_clock::now() - start;
    std::printf("%-36s %8.1f ns each (check %llu)\n", what,
                took.count() / static_cast<double>(positions.size()),
                static_cast<unsigned long long>(sum));
}

void run() {
    LandMap map;
    IdSource ids{0};
    fill(map, ids);
    std::printf("%zu cities, %zu areas\n", map.cities().size(), map.areas().size());
    const auto everywhere = random_positions();
    const std::vector one_place(kQuestions, everywhere.front());
    const auto owner = [&](const wire::WorldPosition& position) {
        const auto* area = map.area_at(position);
        return area == nullptr ? 0U : static_cast<std::uint64_t>(area->id);
    };
    measure("owner, random places", everywhere, owner);
    measure("owner, the same place", one_place, owner);
    measure("areas under a 10 m box", everywhere, [&](const wire::WorldPosition& position) {
        return map.under(*GroundBox::around(position, 5.0F, 5.0F)).areas.size();
    });
}

}  // namespace
}  // namespace vw::land

int main() {
    vw::land::run();
    return 0;
}
