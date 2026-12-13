#pragma once

#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Options/Target.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Core/Ids.hpp>

#include <optional>

namespace vw::client {

/// What the eyes looked at when somebody pinched to walk there. Everything is in the world.
struct WalkGoal {
    struct Place {
        float x = 0.0F;
        float z = 0.0F;
    };

    /// What `target` means, which somebody sees along `look`. `origin` is the place that
    /// everything is measured from, and `head_yaw` counts for a look straight up.
    [[nodiscard]] static WalkGoal of(const Target& target, const Sightline& look, float head_yaw,
                                     const wire::WorldPosition& origin);

    /// Keeps the goal where it is in the world when that is measured from somewhere else.
    void carry(const SceneMove& move);

    /// The way there, like the yaw of a head.
    float yaw = 0.0F;
    /// Empty for the horizon and the sky: then they walk where they look.
    std::optional<Place> place{};
    /// Somebody to walk after. Their place is looked up as they move.
    PlayerId player{};
};

}  // namespace vw::client
