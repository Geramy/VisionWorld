#include "RiverList.hpp"

#include "PlanSteps.hpp"
#include "RiverWays.hpp"

#include <VWNature/Planet/BitPacker.hpp>
#include <VWNature/Planet/BitUnpacker.hpp>

#include <cmath>

namespace vw::nature {
namespace {

constexpr auto kDirectionSteps = 1'073'741'824.0;
constexpr auto kArmSteps = 16.0;

void write_direction(BitPacker& packer, const globe::Vector& direction) {
    for (const auto part : {direction.x, direction.y, direction.z}) {
        packer.write_plain(static_cast<std::uint32_t>(std::lround(part * kDirectionSteps)), 32);
    }
}

globe::Vector read_direction(BitUnpacker& unpacker) {
    const auto part = [&] {
        return static_cast<double>(static_cast<std::int32_t>(unpacker.read_plain(32))) / kDirectionSteps;
    };
    const auto x = part();
    const auto y = part();
    const auto z = part();
    return {x, y, z};
}

}  // namespace

std::vector<std::byte> RiverList::write(const PlanetPlan& plan, const std::vector<std::int32_t>& water) {
    std::vector<std::uint32_t> ways(water.size(), RiverWays::kNone);
    for (const auto& river : plan.rivers) {
        ways[river.from] = RiverWays::way(plan.rings, river.from, river.to);
    }
    BitPacker packer;
    for (std::size_t cell = 0; cell < water.size(); ++cell) {
        if (water[cell] > 0) {
            packer.write_plain(ways[cell], RiverWays::kBits);
        }
    }
    for (const auto& arm : plan.arms) {
        write_direction(packer, arm.from);
        write_direction(packer, arm.to);
        for (const auto value : {arm.from_metres, arm.to_metres, arm.water}) {
            packer.write_plain(
                static_cast<std::uint32_t>(std::lround(static_cast<double>(value) * kArmSteps)), 16);
        }
    }
    return packer.finish();
}

void RiverList::read(std::span<const std::byte> bytes, const std::vector<std::int32_t>& water,
                     PlanetPlan& plan) {
    BitUnpacker unpacker{bytes};
    for (std::uint32_t cell = 0; cell < water.size(); ++cell) {
        if (water[cell] > 0) {
            const auto next = RiverWays::target(plan.rings, cell, unpacker.read_plain(RiverWays::kBits));
            const auto amount = plan_steps::amount(water[cell], plan_steps::kLeastRiver);
            plan.rivers.push_back({cell, next, static_cast<float>(amount)});
        }
    }
    for (auto& arm : plan.arms) {
        arm.from = read_direction(unpacker);
        arm.to = read_direction(unpacker);
        for (auto* value : {&arm.from_metres, &arm.to_metres, &arm.water}) {
            *value = static_cast<float>(static_cast<double>(unpacker.read_plain(16)) / kArmSteps);
        }
    }
}

}  // namespace vw::nature
