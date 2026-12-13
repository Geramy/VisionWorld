#include "SpeedTowns.hpp"
#include "LandLoad.hpp"
#include "TownPlanner.hpp"

#include <VWShared/Core/CommandLine.hpp>
#ifdef VW_HAS_DATABASE
#include <VWStorage/Land/PostgresLandStore.hpp>
#endif

#include <cstdio>
#include <exception>
#include <memory>
#include <span>
#include <string>
#include <utility>

namespace {

constexpr const char* kUsage =
    "[--bots 150, at most 200] [--guests no] [--cities 0, far away]\n"
    "       [--cut 0, sides in tiles of the parcels in the nine cities around the bots]\n"
    "       [--seconds 30] [--changes 0, each second] [--claims 0, one by one, then at once]\n"
    "       [--pause 0, milliseconds that the store takes longer] [--maps 0, large maps open]\n"
    "       [--things 0, around the start, needs --cut] [--paints 0, things changed each second]\n"
    "With VW_DATABASE it fills that database with rubbish.";

template <typename Inner>
void run(const std::shared_ptr<Inner>& inner, const vw::CommandLine& line) {
    const auto bots = line.number<std::uint8_t>("bots", 150);
    const auto cut = line.number<std::uint32_t>("cut", 0);
    const auto cities = line.number<std::uint32_t>("cities", 0);
    vw::bot::TownPlanner planner{*inner};
    planner.settle(bots);
    for (std::int32_t i = 0; cut > 0 && i < 9; ++i) {
        planner.build(vw::bot::SpeedTowns::kNear.at(i % 3 - 1, i / 3 - 1), static_cast<std::int32_t>(cut));
    }
    for (std::uint32_t i = 0; i < cities; ++i) {
        planner.build(vw::bot::SpeedTowns::far(static_cast<std::int32_t>(i)), vw::land::Tile::kPerSide);
    }
    planner.furnish(line.number<std::uint32_t>("things", 0));
    std::printf("%u bots, %u cities far away, %zu pieces of land\n", bots, cities,
                planner.area_count());

    const std::chrono::milliseconds pause{line.number<std::uint32_t>("pause", 0)};
    auto store = std::make_shared<vw::bot::TimedStore<Inner>>(inner, pause);
    vw::bot::LandLoad<Inner> load{std::move(store), bots, line.text("guests", "no") == "yes"};
    load.open_maps(line.number<std::uint32_t>("maps", 0));
    load.paint(line.number<std::uint32_t>("paints", 0));
    load.walk(std::chrono::seconds{line.number<std::uint32_t>("seconds", 30)},
              line.number<std::uint32_t>("changes", 0));
    if (const auto claims = line.number<std::uint32_t>("claims", 0); claims > 0) {
        load.claim_cities(claims, claims);
    }
}

}  // namespace

/// Measures what owning land costs a world. See kUsage.
int main(int argc, char** argv) {
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const vw::CommandLine line{arguments, {"bots", "guests", "cities", "cut", "seconds",
                                               "changes", "claims", "pause", "maps", "things",
                                               "paints"}};
#ifdef VW_HAS_DATABASE
        if (const auto address = vw::storage::DatabaseAddress::from_environment()) {
            run(std::make_shared<vw::storage::PostgresLandStore>(*address), line);
            return 0;
        }
#endif
        run(std::make_shared<vw::land::MemoryLandStore>(), line);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\nUsage: vw_land_load %s\n", error.what(), kUsage);
        return 2;
    }
}
