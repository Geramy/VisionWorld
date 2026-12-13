#pragma once

#include <VWPhysics/Backends/Loom/AmdChip.hpp>
#include <VWPhysics/Backends/Loom/LoomBackEnd.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>

#include <cstdlib>
#include <memory>
#include <string_view>

namespace vw::bench {

/// The chips that can help. VW_KERNELS names the folder that tools/physics/kernels.py filled,
/// VW_CHIP says who helps: gfx1151, gfx1201, or apple10 on a Mac with an M5.
struct BenchChip {
#ifdef __APPLE__
    using Shared = physics::MetalChip;
    static constexpr std::string_view kShared = "apple10";
#else
    using Shared = physics::AmdChip<physics::BackEndId::LoomGfx1151>;
    static constexpr std::string_view kShared = "gfx1151";
#endif
    using Card = physics::AmdChip<physics::BackEndId::LoomGfx1201>;

    template <typename Chip>
    [[nodiscard]] static physics::LoomBackEnd<Chip> open(std::string_view name) {
        const auto* folder = std::getenv("VW_KERNELS");
        const bool is_wanted = folder != nullptr && wanted() == name;
        return physics::LoomBackEnd<Chip>{is_wanted ? std::make_unique<Chip>(folder) : nullptr};
    }
    [[nodiscard]] static std::string_view wanted() {
        const auto* chip = std::getenv("VW_CHIP");
        return chip != nullptr ? chip : "";
    }
};

}  // namespace vw::bench
