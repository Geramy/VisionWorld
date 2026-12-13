#include "ArmList.hpp"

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

std::vector<std::byte> ArmList::write(const std::vector<PlanetPlan::Arm>& arms) {
    BitPacker packer;
    for (const auto& arm : arms) {
        write_direction(packer, arm.from);
        write_direction(packer, arm.to);
        for (const auto value : {arm.from_metres, arm.to_metres, arm.water}) {
            packer.write_plain(
                static_cast<std::uint32_t>(std::lround(static_cast<double>(value) * kArmSteps)), 16);
        }
    }
    return packer.finish();
}

void ArmList::read(std::span<const std::byte> bytes, std::vector<PlanetPlan::Arm>& arms) {
    BitUnpacker unpacker{bytes};
    for (auto& arm : arms) {
        arm.from = read_direction(unpacker);
        arm.to = read_direction(unpacker);
        for (auto* value : {&arm.from_metres, &arm.to_metres, &arm.water}) {
            *value = static_cast<float>(static_cast<double>(unpacker.read_plain(16)) / kArmSteps);
        }
    }
}

}  // namespace vw::nature
