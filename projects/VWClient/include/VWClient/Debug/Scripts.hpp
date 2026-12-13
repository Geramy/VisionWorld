#pragma once

#include <VWClient/Debug/ScriptedButton.hpp>
#include <VWClient/Debug/ScriptedFlick.hpp>
#include <VWClient/Debug/ScriptedHold.hpp>
#include <VWClient/Debug/ScriptedMap.hpp>
#include <VWClient/Debug/ScriptedWalk.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// All that plays the player's hands, for trying things out where there are none.
class Scripts {
public:
    /// What the hands can reach, as last drawn.
    struct Scene {
        const std::optional<RoundTarget>& small_map;
        std::span<const std::optional<RoundTarget>> buttons;
        const LargeMap& large_map;
        HeadPose head;
        std::optional<OptionsMoment> options;
        std::span<const AvatarPose> people;
        RoomPlacement room;
    };

    /// Both must outlive this.
    Scripts(HandReader& hands, HeadTracker& head)
        : walk_(hands, head), flick_(hands), button_(hands), hold_(hands), map_(hands) {}

    /// Moves on by one frame, before anyone reads the pinches.
    void advance(float seconds, const Scene& scene) {
        walk_.advance(seconds);
        flick_.advance(seconds);
        button_.advance(seconds, scene.buttons, scene.head);
        hold_.advance(seconds, scene.head, scene.options, scene.people, scene.room);
        map_.advance(seconds, scene.small_map, scene.large_map, scene.head, scene.options);
    }

private:
    ScriptedWalk walk_;
    ScriptedFlick flick_;
    ScriptedButton button_;
    ScriptedHold hold_;
    ScriptedMap map_;
};

}  // namespace vw::client
