#pragma once

#include <VWPhysics/Core/Handles.hpp>

#include <cstdint>

namespace vw::physics {

/// What a rule or a listener gets to know about a thing.
struct BodyCard {
    BodyId body{};
    KindId kind{};
    /// Whatever the game wants to remember: a person, a piece of land, a game.
    std::uint64_t tag = 0;
};

}  // namespace vw::physics
