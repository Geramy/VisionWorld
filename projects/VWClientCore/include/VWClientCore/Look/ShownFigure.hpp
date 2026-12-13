#pragma once

#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

namespace vw::client {

/// The player's own figure, which only they see while they change it.
struct ShownFigure {
    /// No player has it.
    static constexpr PlayerId kId{~std::uint64_t{0}};

    AvatarPose pose;
    DressingRoom::Look look;
    /// It turns as a whole, without a step; see Turntable.
    float turned = 0.0F;
};

}  // namespace vw::client
