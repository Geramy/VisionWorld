#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Pinches the menu button by itself, as the simulator has no hands. Launch with
/// "-ScriptedButton 6" to do so every six seconds, with the hand that walks. In between,
/// one pinch pulls away from it, which must neither open the menu nor walk.
class ScriptedButton {
public:
    explicit ScriptedButton(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds, const std::optional<RoundTarget>& button);

private:
    HandReader& hands_;
    float every_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
};

}  // namespace vw::client
