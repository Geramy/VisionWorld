#pragma once

#include <VWPhysics/Core/Handles.hpp>
#include <VWPhysics/Pulling/Pull.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>

namespace vw::loose {

enum class Hand : std::uint8_t { Left, Right };

/// Somebody has a thing in one hand.
struct Hold {
    /// Someone who was not heard of for so long has let go: their connection is gone.
    static constexpr std::uint32_t kPatienceTicks = 15;
    /// A thing that cannot follow slips out of the hand: further away than this for so long.
    static constexpr double kSlipsMetres = 0.6;
    static constexpr std::uint32_t kSlipsTicks = 10;

    PlayerId who{};
    Hand hand = Hand::Right;
    physics::BodyId thing{};
    /// Where they want it at the end of the tick in which they were heard.
    physics::Pull wish{};
    std::uint32_t quiet_ticks = 0;
    std::uint32_t strained_ticks = 0;
    /// The hand opens at the end of the tick.
    bool is_opening = false;
};

}  // namespace vw::loose
