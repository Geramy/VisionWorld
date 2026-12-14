#pragma once

#include <VWClientCore/Body/PersonalSpace.hpp>
#include <VWClientCore/Movement/GestureReach.hpp>
#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>

namespace vw::client {

enum class DarkEdges { Off, Normal, Strong };

/// What the player chose so that moving feels good. New people start with the calm
/// choices. All of them may change at any time, and also work as launch arguments:
/// "-WalkWith left", "right" or "either", "-WalkingSpeed slow", "normal" or "fast",
/// "-Running YES", "-DarkEdges off", "normal" or "strong", "-PersonalSpace off", "normal" or
/// "large", "-OwnArms NO", "-ShareHands NO", and "-SteerByHand YES", which "-WalkingGesture
/// small", "normal" or "large" and "-WalkOnAfterFlick YES" belong to.
class ComfortSettings {
public:
    [[nodiscard]] static WalkingWith walks_with();
    /// Moving the hand that pinches pushes the player, instead of only holding it.
    [[nodiscard]] static bool steers_by_hand();
    [[nodiscard]] static Pace pace();
    [[nodiscard]] static Pace controller_pace();
    [[nodiscard]] static float controller_look_speed();
    [[nodiscard]] static bool may_run();
    [[nodiscard]] static GestureReach gesture();
    [[nodiscard]] static bool walks_on();
    [[nodiscard]] static DarkEdges dark_edges();
    [[nodiscard]] static PersonalSpace personal_space();
    /// Whether the player sees the arms and hands of their avatar as their own.
    [[nodiscard]] static bool shows_own_arms();
    /// Whether others may know how the player holds their head and hands.
    [[nodiscard]] static bool shares_hands();
};

}  // namespace vw::client
