#pragma once

#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>
#include <VWClientCore/Look/Turntable.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <optional>

namespace vw::client {

/// Puts the figure of the dressing room into the world: life-size, within a few steps,
/// and beside where the window opens, so that neither hides the other.
class Showroom {
public:
    /// `room` must outlive it.
    explicit Showroom(DressingRoom& room) : room_(room) {}

    /// `player` is where they stand in their room, if that is known.
    void advance(const std::optional<PlayerStance>& player, float seconds);

    /// In the world, whose origin the room is placed from.
    [[nodiscard]] std::optional<ShownFigure> figure(const RoomPlacement& room) const;

private:
    DressingRoom& room_;
    DressingRoom::Look look_;
    Turntable table_;
    /// In the player's room. It stays there until it is called for again.
    std::optional<PlayerStance> place_;
};

}  // namespace vw::client
