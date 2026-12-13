#pragma once

#include <VWClient/Input/HandTracker.hpp>
#include <VWClientCore/Body/ActedBody.hpp>
#include <VWClientCore/Body/BodyUnderHead.hpp>
#include <VWClientCore/Body/RealHands.hpp>
#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Look/OwnFigure.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>

#include <simd/simd.h>

#include <optional>

namespace vw::client {

/// Lets the player see the body of their avatar as their own, with its hands where their
/// real ones are, and lets others see it like that. For the hands, the player needs to have
/// allowed the app to see them. ComfortSettings says what they want, and counts at once.
class OwnBody {
public:
    /// Both must outlive it.
    OwnBody(HandTracker& hands, DressingRoom& room);

    /// How others know the player, which decides how those look who have not chosen.
    void belongs_to(PlayerId player) { player_ = player; }

    /// Moves on to the next frame. `walks_towards` is in the world and empty while they
    /// stand, `usual_eyes` is how high they have their eyes in their room, and `lift` is how
    /// much higher the eyes of their avatar are.
    void advance(const std::optional<float>& walks_towards, float usual_eyes, float lift, float seconds);

    /// As late as possible before the picture, for the moment when the player sees it.
    [[nodiscard]] std::optional<OwnFigure> figure(const simd_float4x4& room_from_head, double shown_at,
                                                  const RoomPlacement& room);

    /// How the player holds themselves, for others, as of the last figure(). Empty when they
    /// do not want others to know.
    [[nodiscard]] std::optional<avatar::TrackedBody> shared() const;

private:
    void choose_look();

    HandTracker& hands_;
    DressingRoom& room_;
    /// Only in the simulator, where nobody has hands.
    std::optional<ActedBody> acted_;
    PlayerId player_{};
    DressingRoom::Look look_;
    bool is_dressing_ = false;
    BodyUnderHead body_;
    RealHands real_;
    std::optional<float> walks_towards_;
    float usual_eyes_ = 0.0F;
    float lift_ = 0.0F;
    float seconds_ = 0.0F;
    std::optional<avatar::TrackedBody> shared_;
};

}  // namespace vw::client
