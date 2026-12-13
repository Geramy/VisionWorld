#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vw::physics {

/// The pieces of a step. Each has fixed inputs and outputs in flat arrays (its job), so that
/// each can run on the processor or on a graphics chip, whatever the others do.
enum class StageId : std::uint8_t {
    Forces,
    Bounds,
    Neighbours,
    PairContacts,
    GroundContacts,
    Solver,
    Movement,
    Rays,
    Water,
    Wind,
    Particles,
    Cloth,
};
inline constexpr std::size_t kStages = 12;

[[nodiscard]] constexpr std::string_view name(StageId stage) {
    constexpr std::string_view kNames[kStages]{"forces", "bounds", "neighbours", "pair contacts",
                                               "ground contacts", "solver", "movement", "rays",
                                               "water", "wind", "particles", "cloth"};
    return kNames[static_cast<std::size_t>(stage)];
}

/// Whether server and headset have to agree on the results of a stage.
enum class Agreement : std::uint8_t {
    /// The same bytes everywhere. Another back end may run it only where a test has shown
    /// that it gives them.
    SameBytes,
    /// Only for the eye.
    LooksOnly,
};

}  // namespace vw::physics
