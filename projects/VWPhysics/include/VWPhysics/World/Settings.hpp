#pragma once

#include <VWPhysics/Core/Handles.hpp>

#include <cstddef>

namespace vw::physics {

/// The same on the server and on every headset, or their worlds go different ways.
struct Settings {
    /// The world's own pace: one step for each tick of the server. Whoever draws more often
    /// shows something between two steps.
    static constexpr int kStepsPerSecond = 30;

    float step_seconds = 1.0F / kStepsPerSecond;
    /// Each step is cut into so many small ones for what touches. With fewer, high stacks
    /// lean until they fall.
    int parts_per_step = 8;

    /// Slower than this, in metres or radians per second, for so long, and it sleeps.
    float still_speed = 0.05F;
    float seconds_until_sleep = 0.5F;
    /// What lies against others in a heap may still slide a little now and then. Below this
    /// speed it falls asleep too, only so many times later, or one thing keeps hundreds awake.
    float creep_speed = 0.25F;
    float creep_times_later = 5.0F;

    /// Meeting faster than this is a Hit.
    float hit_speed = 1.0F;
    /// Slower than this nothing bounces.
    float bounce_speed = 1.0F;

    std::size_t most_bodies = 65'536;
    /// What the land is made of.
    MaterialId ground{};
    /// Higher above the sea than this there is no land to look for.
    double highest_ground = 9'000.0;
};

}  // namespace vw::physics
