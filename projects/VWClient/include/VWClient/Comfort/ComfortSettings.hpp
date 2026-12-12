#pragma once

#include <VWClientCore/Movement/Pace.hpp>

namespace vw::client {

enum class DarkEdges { Off, Normal, Strong };

/// What the player chose so that moving feels good. New people start with the calm
/// choices. All of them may change at any time, and also work as launch arguments:
/// "-WalkingSpeed slow", "normal" or "fast", "-Running YES", and "-DarkEdges off",
/// "normal" or "strong".
class ComfortSettings {
public:
    [[nodiscard]] static Pace pace();
    [[nodiscard]] static DarkEdges dark_edges();
};

}  // namespace vw::client
