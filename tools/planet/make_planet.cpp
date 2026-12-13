// Makes the planet that everybody plays on and writes its plan, see docs/Planet.md.
// Usage: vw_make_planet FILE [SEED]

#include "Climate.hpp"
#include "Heights.hpp"
#include "Mouths.hpp"
#include "Water.hpp"
#include "World.hpp"

#include <VWNature/Planet/PlanFile.hpp>

#include <cstdio>
#include <exception>
#include <fstream>
#include <string>

namespace {

using namespace vw::planet_maker;
using vw::nature::PlanetPlan;
using vw::nature::PlanFile;

/// The planet of Vision World.
constexpr std::uint64_t kSeed = 11;
/// Cells from the equator to a pole, 2.2 km each.
constexpr std::uint32_t kQuarter = 1'024;
constexpr auto kShareOfLand = 0.36;
constexpr auto kRoundsOfWear = 25;
/// Millions of cubic metres a year. Smaller rivers are found when the ground is made.
constexpr auto kLeastRiver = 900.0F;

PlanetPlan make(std::uint64_t seed) {
    World world{seed, kQuarter};
    Heights heights{world, kShareOfLand};
    Climate::settle(world);
    Water::wear(world, heights.rise(), kRoundsOfWear);
    heights.settle();
    heights.make_hollows();
    Climate::settle(world);
    Water::run(world, Water::Hollows::KeepAsLakes);
    Mouths::make_deltas(world);
    Water::run(world, Water::Hollows::KeepAsLakes);
    Mouths::make_green(world);

    PlanetPlan plan{kQuarter};
    plan.seed = seed;
    for (std::uint32_t cell = 0; cell < world.net.cells(); ++cell) {
        plan.rain[cell] = world.rain[cell] + world.green[cell];
        if (world.is_land(cell) && world.below[cell] != World::kNowhere) {
            plan.river[cell] = world.water[cell] >= kLeastRiver ? world.water[cell] / 1'000.0F : 0.0F;
            plan.below[cell] = world.below[cell];
        }
    }
    plan.height = std::move(world.height);
    plan.warmth = std::move(world.warmth);
    plan.lake = std::move(world.lake);
    plan.arms = std::move(world.arms);
    return plan;
}

}  // namespace

int main(int count, char** arguments) {
    if (count != 2 && count != 3) {
        std::fprintf(stderr, "Usage: vw_make_planet FILE [SEED]\n");
        return 2;
    }
    try {
        const auto bytes = PlanFile::write(make(count == 3 ? std::stoull(arguments[2]) : kSeed));
        std::ofstream file{arguments[1], std::ios::binary};
        file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!file.flush()) {
            std::fprintf(stderr, "Cannot write %s\n", arguments[1]);
            return 1;
        }
        const auto mark = PlanFile::mark(bytes);
        std::printf("%zu bytes, check sum %016llx\n", bytes.size(), static_cast<unsigned long long>(mark.check));
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    return 0;
}
