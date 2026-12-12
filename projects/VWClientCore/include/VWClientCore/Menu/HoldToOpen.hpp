#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <algorithm>

namespace vw::client {

/// Notices when the player pinches with the hand that does not walk and holds it
/// still. Nothing else counts: not the walking hand, not both hands at once, and not
/// a hand that moves.
class HoldToOpen {
public:
    static constexpr float kHoldSeconds = 0.5F;
    /// A quick pinch shows nothing.
    static constexpr float kQuietSeconds = 0.12F;
    static constexpr float kStillMetres = 0.04F;

    /// How full the ring is, from 0 to 1, for a pinch held that long.
    [[nodiscard]] static constexpr float progress(float held_seconds) {
        return std::clamp((held_seconds - kQuietSeconds) / (kHoldSeconds - kQuietSeconds), 0.0F,
                          1.0F);
    }

    struct Hold {
        /// How full the ring is, from 0 to 1.
        float progress = 0.0F;
        /// True once for each hold, in the frame in which it is complete.
        bool is_complete = false;
    };

    /// Call it once a frame, with the time since the last one.
    [[nodiscard]] Hold read(const HeldPinches& hands, float seconds);

private:
    void begin(const Pinch& pinch);

    Pinch start_;
    float held_seconds_ = 0.0F;
    /// Complete or broken off. Only a new pinch counts again.
    bool is_over_ = true;
};

}  // namespace vw::client
