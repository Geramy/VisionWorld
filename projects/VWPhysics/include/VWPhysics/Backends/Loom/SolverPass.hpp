#pragma once

#include <VWPhysics/Solver/Softness.hpp>

#include <cstdint>

namespace vw::physics {

/// What the solver's kernels are told about one kind of pass. The layout is fixed.
struct SolverPass {
    struct Soft {
        float push = 0.0F;
        float keep = 1.0F;
        float forget = 0.0F;
        float unused = 0.0F;
    };
    Soft loose;
    Soft firm;
    float per_second = 0.0F;
    /// Of one small step.
    float seconds = 0.0F;
    float bounce_speed = 0.0F;
    /// Small steps in a step.
    std::uint32_t parts = 0;

    /// Pushes apart what overlaps, as GroupSolver does.
    [[nodiscard]] static SolverPass pushing(float seconds, float bounce_speed,
                                            std::uint32_t parts) {
        constexpr float kFastestSpring = 30.0F;
        constexpr float kDamping = 10.0F;
        auto pass = holding(seconds, bounce_speed, parts);
        const auto hertz =
            0.25F * pass.per_second < kFastestSpring ? 0.25F * pass.per_second : kFastestSpring;
        pass.loose = soft(Softness::of(seconds, hertz, kDamping));
        pass.firm = soft(Softness::of(seconds, 2.0F * hertz, kDamping));
        return pass;
    }
    /// Only keeps them from coming closer.
    [[nodiscard]] static SolverPass holding(float seconds, float bounce_speed,
                                            std::uint32_t parts) {
        return {{}, {}, 1.0F / seconds, seconds, bounce_speed, parts};
    }

private:
    [[nodiscard]] static Soft soft(const Softness& from) {
        return {from.push, from.keep, from.forget, 0.0F};
    }
};
static_assert(sizeof(SolverPass) == 48);

}  // namespace vw::physics
