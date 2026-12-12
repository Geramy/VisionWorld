#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>

namespace vw::client {

/// Pretends to be the player's hands, because the simulator has none. Launch with
/// "-ScriptedWalk YES" to turn to the east, run from the hill to the beach, try to
/// walk into the sea and look back.
class ScriptedWalk {
public:
    ScriptedWalk();

    [[nodiscard]] bool is_on() const { return is_on_; }

    /// What the hands do after `seconds` more.
    [[nodiscard]] const HeldPinches& advance(float seconds);

private:
    bool is_on_;
    float now_ = 0.0F;
    HeldPinches held_;
};

}  // namespace vw::client
