#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Pinches the buttons at the side by itself, as the simulator has no hands. Launch with
/// "-ScriptedButton 6" to do so every six seconds, each button twice, to open and to close.
/// In between, one pinch pulls away from it, which must do nothing.
class ScriptedButton {
public:
    explicit ScriptedButton(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds, std::span<const std::optional<RoundTarget>> buttons);

private:
    HandReader& hands_;
    float every_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
};

}  // namespace vw::client
