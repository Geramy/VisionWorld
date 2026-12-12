#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/StickControls.hpp>

#include <cstdint>

namespace vw::client {

/// What the player asks for, from whichever of hands and game controller they use.
class PlayerControls {
public:
    /// `hands` must outlive this.
    explicit PlayerControls(HandReader& hands) : hands_(hands) {}

    /// `head` is in the player's room.
    [[nodiscard]] WalkInput read(const PlayerStance& head, float seconds);

    /// While paused the player does not move, whatever their hands do. What they hold
    /// at that moment does not count afterwards either.
    void set_paused(bool is_paused);

private:
    HandReader& hands_;
    bool is_paused_ = false;
    /// The last pinch that began while paused.
    std::uint32_t ignored_pinch_ = 0;
    PinchControls pinches_;
    StickControls sticks_;
};

}  // namespace vw::client
