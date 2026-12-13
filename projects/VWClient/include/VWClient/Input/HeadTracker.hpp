#pragma once

#include <ARKit/ARKit.h>
#include <CompositorServices/CompositorServices.h>

#include <VWClientCore/World/PlayerStance.hpp>

#include <optional>

namespace vw::client {

/// Knows where the player's head is, and predicts where it will be when a frame
/// reaches their eyes.
class HeadTracker {
public:
    /// A headset measures from the floor. The simulator reports the head at height zero, which
    /// would leave the eyes inside the ground, so there the player's room begins lower.
    static constexpr float kMissingEyeHeight = TARGET_OS_SIMULATOR ? 1.6F : 0.0F;

    HeadTracker();
    ~HeadTracker();

    HeadTracker(const HeadTracker&) = delete;
    HeadTracker& operator=(const HeadTracker&) = delete;

    /// Gives the drawable the predicted head position, which the system needs to
    /// keep the picture steady, and returns it as room_from_head. Identity before
    /// tracking starts.
    simd_float4x4 place(cp_drawable_t drawable);

    /// Where the last predicted head position puts the player in their room. Empty
    /// before tracking starts.
    [[nodiscard]] const std::optional<PlayerStance>& stance() const { return stance_; }

    /// How high the neck is over the floor, and when. Empty before tracking starts.
    [[nodiscard]] const std::optional<float>& neck_height() const { return neck_height_; }
    [[nodiscard]] double seen_at() const { return seen_at_; }

    /// For the simulator, where no head moves by itself. Radians to the left, and
    /// metres above where the simulator has the head.
    void pretend_to_turn(float angle);
    void pretend_to_rise(float metres);

private:
    ar_session_t session_;
    ar_world_tracking_provider_t provider_;
    simd_float4x4 look_direction_;
    float pretended_rise_ = 0.0F;
    std::optional<PlayerStance> stance_;
    std::optional<float> neck_height_;
    double seen_at_ = 0.0;
};

}  // namespace vw::client
