#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Pinches the round buttons by itself, as the simulator has no hands. Launch with
/// "-ScriptedButton 8" to do so every eight seconds, each button twice, to open with the left
/// hand and to close with the right one, and the first one before it when the bar is folded. In between the left hand walks, and one pinch pulls
/// away from the button, which must do nothing.
class ScriptedButton {
public:
    explicit ScriptedButton(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds, std::span<const std::optional<RoundTarget>> buttons,
                 const HeadPose& head);

private:
    HandReader& hands_;
    float every_seconds_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
    bool was_folded_ = false;
};

}  // namespace vw::client
