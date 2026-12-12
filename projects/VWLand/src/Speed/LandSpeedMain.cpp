#include <VWLand/Access/PermissionResolver.hpp>
#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/Core/IdSource.hpp>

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
            changes.cities.put.push_back({city, place, "City", PersonId{++person}, {}, {}, {}});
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

/// A long access list on every area of the city in the middle, where nothing that it
/// gives fits the person who asks.
AccessList long_list(AreaId area) {
    auto list = AccessList::open_to_visitors(area);
    for (std::uint64_t i = 0; i < 250; ++i) {
        list.grants.emplace(PersonId{1'000'000 + i}, Grant{{Action::Build}, {}});
        list.bans.emplace(PersonId{2'000'000 + i}, Term{});
    }
    return list;
}

/// Spread over a little more than the claimed land, so the processor cannot guess.
std::vector<wire::WorldPosition> random_positions() {
    std::mt19937 random{1};
    // Straight from the engine, as the library's distributions differ between systems.
    const auto sector = [&] {
        return static_cast<std::int32_t>(random() % (kCitiesPerSide + 2)) - kCitiesPerSide / 2 - 1;
    };
    const auto metres = [&] { return static_cast<float>(random() % 16'384) / 16.0F; };
    std::vector<wire::WorldPosition> positions;
    positions.reserve(kQuestions);
    for (std::size_t i = 0; i < kQuestions; ++i) {
        const auto sector_x = sector();
        const auto sector_z = sector();
        const auto x = metres();
        const auto z = metres();
        positions.emplace_back(sector_x, sector_z, wire::Vec3{x, 0.0F, z});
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

    People people;
    for (std::uint64_t i = 1; i <= map.cities().size(); ++i) {
        people.apply({.people = {.put = {{.id = PersonId{i}, .name = {}, .suspended = {}}}, .gone = {}},
                      .identities = {},
                      .devices = {},
                      .friendships = {},
                      .blocks = {},
                      .groups = {}});
    }
    const RegionMap regions;
    AccessBook access;
    const PermissionResolver resolver{map, regions, people, access};
    const auto may_build = [&](const wire::WorldPosition& position) {
        return std::uint64_t{resolver.explain({PersonId{1}, Action::Build, position, 0.0F, {}})
                                 .is_allowed};
    };
    measure("may build, random places", everywhere, may_build);
    measure("may build, the same place", one_place, may_build);
    access.apply({.put = {long_list(map.area_at(one_place.front())->id)}, .gone = {}});
    measure("the same, with 501 names listed", one_place, may_build);
}

}  // namespace
}  // namespace vw::land

int main() {
    vw::land::run();
    return 0;
}
