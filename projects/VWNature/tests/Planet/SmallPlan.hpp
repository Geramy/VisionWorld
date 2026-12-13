#pragma once

#include <VWNature/Planet/PlanFile.hpp>
#include <VWNature/Planet/SpaceNoise.hpp>

#include <algorithm>
#include <cstdint>

namespace vw::nature {

/// A planet with coarse cells, some continents and a few rivers.
struct SmallPlan {
    /// With more rings, every river has less land around it, which is worked out sooner.
    [[nodiscard]] static PlanetPlan make(std::uint32_t rings_to_equator = 32) {
        PlanetPlan plan{rings_to_equator};
        plan.seed = 7;
        const SpaceNoise noise{5};
        const auto& rings = plan.rings;
        for (std::uint32_t cell = 0; cell < rings.cells(); ++cell) {
            const auto direction = rings.direction_of(cell);
            const auto height = 2'500.0 * noise.waves(direction * 1.5, 4, 0.5, 0);
            plan.height[cell] = static_cast<float>(height);
            plan.warmth[cell] = static_cast<float>(28.0 - 55.0 * direction.y * direction.y);
            plan.rain[cell] = static_cast<float>(std::max(0.0, 1.0 + noise.wave(direction * 3.0, 9)));
            plan.lake[cell] = cell % 97 == 0 && height > 0.0 ? 12.0F : 0.0F;
            if (cell % 5 == 0 && height > 0.0 && cell + 1 < rings.first(rings.ring_of(cell) + 1)) {
                plan.river[cell] = 1.0F + static_cast<float>(cell % 300);
                plan.below[cell] = cell + 1;
            }
        }
        plan.arms.push_back({{0.0, 0.0, 1.0}, {0.0, 1.0, 0.0}, 3.0F, 2.5F, 40.0F});
        return plan;
    }

    /// The same as the game keeps it.
    [[nodiscard]] static KeptPlan kept() { return PlanFile::read(PlanFile::write(make())); }
};

}  // namespace vw::nature
