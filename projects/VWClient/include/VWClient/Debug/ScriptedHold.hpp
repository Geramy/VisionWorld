#pragma once

#include <VWClient/Input/HandReader.hpp>

#include <cstdint>

namespace vw::client {

/// Pinches and holds by itself, as the simulator has no hands. Launch with
/// "-ScriptedHold 6" to do so every six seconds. In between, one hold is broken off
/// half way and one is made with both hands, and neither may open the menu.
class ScriptedHold {
public:
    explicit ScriptedHold(HandReader& hands);

    /// Moves on by one frame.
    void advance(float seconds);

private:
    HandReader& hands_;
    float every_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
};

}  // namespace vw::client
