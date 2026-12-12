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

    /// How high the neck is over the floor. Empty before tracking starts.
    [[nodiscard]] const std::optional<float>& neck_height() const { return neck_height_; }

    /// For the simulator, where no head turns by itself. Radians to the left.
    void pretend_to_turn(float angle);

private:
    ar_session_t session_;
    ar_world_tracking_provider_t provider_;
    simd_float4x4 look_direction_;
    std::optional<PlayerStance> stance_;
    std::optional<float> neck_height_;
};

}  // namespace vw::client
