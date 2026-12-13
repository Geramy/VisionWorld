#pragma once

#include <VWNature/Planet/PlanetPlan.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::nature {

/// The arms of deltas as bytes.
struct ArmList {
    [[nodiscard]] static std::vector<std::byte> write(const std::vector<PlanetPlan::Arm>& arms);
    /// Fills as many as there are.
    static void read(std::span<const std::byte> bytes, std::vector<PlanetPlan::Arm>& arms);
};

}  // namespace vw::nature
