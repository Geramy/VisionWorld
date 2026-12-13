#pragma once

#include <VWClientCore/Body/PersonalSpace.hpp>
#include <VWClientCore/Movement/GestureReach.hpp>
#include <VWClientCore/Movement/Pace.hpp>

namespace vw::client {

enum class DarkEdges { Off, Normal, Strong };

/// What the player chose so that moving feels good. New people start with the calm
/// choices. All of them may change at any time, and also work as launch arguments:
/// "-WalkingSpeed slow", "normal" or "fast", "-Running YES", "-WalkingGesture small",
/// "normal" or "large", "-WalkOnAfterFlick YES", "-DarkEdges off", "normal" or "strong",
/// and "-PersonalSpace off", "normal" or "large".
class ComfortSettings {
public:
    [[nodiscard]] static Pace pace();
    [[nodiscard]] static bool may_run();
    [[nodiscard]] static GestureReach gesture();
    [[nodiscard]] static bool walks_on();
    [[nodiscard]] static DarkEdges dark_edges();
    [[nodiscard]] static PersonalSpace personal_space();
};

}  // namespace vw::client
