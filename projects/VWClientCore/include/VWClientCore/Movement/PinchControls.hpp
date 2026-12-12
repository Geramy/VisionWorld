#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>

#include <cstdint>

namespace vw::client {

/// Reads hands as if they held sticks: a pinch grabs a stick where it starts, and
/// moving the hand pushes it.
class PinchControls {
public:
    /// A hand is never quite still.
    static constexpr float kStillMetres = 0.03F;
    static constexpr float kFullPushMetres = 0.15F;
    static constexpr float kMetresPerTurn = 0.08F;

    [[nodiscard]] WalkInput read(const HeldPinches& pinches, float head_yaw);

private:
    struct Grip {
        std::uint32_t number = 0;
        float x = 0.0F;
        float z = 0.0F;
        float head_yaw = 0.0F;
    };

    /// How far the hand has moved, seen from where the head faced at the start.
    static WalkInput pull(Grip& grip, const Pinch& pinch, float head_yaw);

    Grip walking_;
    Grip turning_;
    /// Where the turning hand made its last step, in metres to the right.
    float turned_at_ = 0.0F;
};

}  // namespace vw::client
