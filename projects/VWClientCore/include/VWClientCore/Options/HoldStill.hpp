#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

#include <algorithm>
#include <optional>

namespace vw::client {

/// Notices when someone pinches and holds still. A quick pinch is a click, and a hand that
/// moves walks.
class HoldStill {
public:
    static constexpr float kHoldSeconds = 0.5F;
    /// A quick pinch shows nothing.
    static constexpr float kQuietSeconds = 0.12F;

    /// How full the ring is, from 0 to 1, for a pinch held that long.
    [[nodiscard]] static constexpr float progress(float held_seconds) {
        return std::clamp((held_seconds - kQuietSeconds) / (kHoldSeconds - kQuietSeconds), 0.0F,
                          1.0F);
    }

    /// Call it once a frame with the pinch that could walk, if any, and whether it does.
    /// True once for each hold, in the frame in which it is complete.
    [[nodiscard]] bool update(const std::optional<Pinch>& pinch, bool is_walking, float seconds);

    /// The pinch as it began, while it can still become a hold.
    [[nodiscard]] const std::optional<Pinch>& pinch() const { return pinch_; }
    /// How full the ring is, from 0 to 1.
    [[nodiscard]] float progress() const { return pinch_ ? progress(held_seconds_) : 0.0F; }

private:
    std::optional<Pinch> pinch_;
    float held_seconds_ = 0.0F;
    /// The last pinch, which is complete or broken off. Only a new one counts again.
    std::uint32_t over_ = 0;
};

}  // namespace vw::client
