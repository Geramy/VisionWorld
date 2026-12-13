#pragma once

namespace vw::physics {

/// How much room somebody takes, in metres.
struct PersonSize {
    float height = 1.7F;
    float radius = 0.25F;
    /// They climb what is no higher than this without noticing: a kerb, a stair.
    float step_up = 0.35F;

    [[nodiscard]] constexpr PersonSize scaled(float scale) const {
        return {height * scale, radius * scale, step_up * scale};
    }
};

}  // namespace vw::physics
