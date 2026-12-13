#pragma once

#include <VWNature/Planet/CellWays.hpp>
#include <VWNature/Planet/CodedCells.hpp>
#include <VWNature/Planet/FewCells.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>
#include <VWNature/Planet/Rings.hpp>

#include <cstdint>
#include <vector>

namespace vw::nature {

/// A PlanetPlan as a PlanFile has it, for using it: the same numbers in a quarter of the room.
struct KeptPlan {
    /// With room, for changing it and writing it again.
    [[nodiscard]] PlanetPlan unpacked() const;

    std::uint64_t seed;
    Rings rings;
    CodedCells<std::uint16_t> height;
    CodedCells<std::uint8_t> warmth;
    CodedCells<std::uint8_t> rain;
    FewCells<float> lake;
    FewCells<float> river;
    CellWays below;
    std::vector<PlanetPlan::Arm> arms;
};

}  // namespace vw::nature
