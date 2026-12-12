#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Asks for the options of what is ahead by itself, as the simulator has no hands. Launch
/// with "-ScriptedHold 8" to pinch and hold every eight seconds, and to choose the first row
/// half of that time later. "-ScriptedHoldDown 6" looks that many degrees down, and
/// "-ScriptedHoldPerson YES" at someone instead.
class ScriptedHold {
public:
    explicit ScriptedHold(HandReader& hands);

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds, const HeadPose& head, const std::optional<OptionsMoment>& options,
                 std::span<const AvatarPose> people, const RoomPlacement& room);

private:
    HandReader& hands_;
    float every_seconds_;
    float down_;
    bool is_for_people_;
    float now_ = 0.0F;
    std::uint32_t round_ = 0;
    /// Where the row is at which the hand pinches.
    std::optional<Ray> row_;
};

}  // namespace vw::client
