#include <VWNature/Planet/KeptPlan.hpp>

namespace vw::nature {

PlanetPlan KeptPlan::unpacked() const {
    PlanetPlan plan{rings.quarter()};
    plan.seed = seed;
    for (std::uint32_t cell = 0; cell < rings.cells(); ++cell) {
        plan.height[cell] = height[cell];
        plan.warmth[cell] = warmth[cell];
        plan.rain[cell] = rain[cell];
        plan.lake[cell] = lake[cell];
        plan.river[cell] = river[cell];
        plan.below[cell] = below[cell];
    }
    plan.arms = arms;
    return plan;
}

}  // namespace vw::nature
