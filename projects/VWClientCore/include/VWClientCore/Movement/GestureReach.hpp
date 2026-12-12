#pragma once

namespace vw::client {

enum class GestureSize { Small, Normal, Large };

/// How far a pinching hand moves to walk, in metres. In the normal size fingers and
/// wrist are enough, and the arm can rest.
struct GestureReach {
    /// A hand starts to push when it is so far from where it pinched.
    float start = 0.008F;
    float full_walk = 0.045F;
    /// Far enough beyond a full push that nobody runs by accident.
    float run = 0.07F;
    float full_run = 0.11F;

    [[nodiscard]] static constexpr GestureReach of(GestureSize size) {
        switch (size) {
            case GestureSize::Small:
                return {.start = 0.008F, .full_walk = 0.03F, .run = 0.05F, .full_run = 0.08F};
            case GestureSize::Normal:
                return {};
            case GestureSize::Large:
                return {.start = 0.015F, .full_walk = 0.1F, .run = 0.14F, .full_run = 0.2F};
        }
        return {};
    }
};

}  // namespace vw::client
