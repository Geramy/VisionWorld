#pragma once

#include <VWClientCore/Movement/WalkInput.hpp>

namespace vw::client {

/// Keeps walking after a flick, like a page that scrolls on: the player lets go while
/// the hand still moves the way it pushes. They steer by looking. Any new pinch stops
/// them softly, or takes over when it pushes.
class WalkOn {
public:
    /// A hand that lets go slower than this stops, so nobody walks on by accident.
    static constexpr float kFlickMetresPerSecond = 0.25F;
    static constexpr float kStopSeconds = 0.6F;
    /// A share of full walking.
    static constexpr float kSlowest = 0.5F;

    /// Call it once a frame. `asked` is what the hands ask for themselves, and `onward` how
    /// fast the one that walks moves on the way it pushes, in metres a second.
    [[nodiscard]] WalkInput update(const WalkInput& asked, bool is_pinching, float onward,
                                   float seconds);

    /// Stops them when something blocks the way.
    void notice_speed(float metres_per_second, float seconds);
    /// Softly, as with a pinch.
    void stop() { is_stopping_ = true; }
    /// At once, for when the player is suddenly somewhere else.
    void forget() { *this = {}; }

    [[nodiscard]] bool is_on() const { return share_ > 0.0F && !is_stopping_; }

private:
    void begin();

    /// What the hands last asked for, and how fast they moved.
    WalkInput asked_;
    float onward_ = 0.0F;
    bool was_pinching_ = false;
    /// The way they go, 1 long, and how fast.
    float right_ = 0.0F;
    float forward_ = 0.0F;
    float share_ = 0.0F;
    bool is_stopping_ = false;
    float stopping_seconds_ = 0.0F;
    float blocked_seconds_ = 0.0F;
};

}  // namespace vw::client
