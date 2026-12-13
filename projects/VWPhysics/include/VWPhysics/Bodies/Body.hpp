#pragma once

#include <VWPhysics/Bodies/SlotBook.hpp>
#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Registry/BodyCard.hpp>
#include <VWPhysics/Registry/BodyKind.hpp>
#include <VWPhysics/Shapes/Shape.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cstdint>

namespace vw::physics {

/// Where a thing is.
struct Stand {
    globe::Place place;
    Turn turn;
};

/// How it moves.
struct Flight {
    Real3 speed;
    /// Seconds since it last moved noticeably.
    float still_for = 0.0F;
    Real3 spin;
    float unused = 0.0F;
};

/// What gravity and forces add to its motion in one second.
struct Gain {
    Real3 speed;
    Real3 spin;
    /// Water, an engine or a hand moves it, so it does not only settle when it is slow.
    bool is_pushed = false;
};

/// What a thing is. This changes seldom.
struct Body {
    static constexpr std::uint32_t kNone = SlotBook::kNone;

    Shape shape;
    BodyCard card;
    MaterialId material{};
    Motion motion = Motion::Free;
    bool is_asleep = false;
    /// It was put in asleep, so nobody has looked yet for what it stands on or carries.
    bool is_unmet = false;
    /// The land under it is not known yet, so it stays where it is.
    bool is_waiting = false;
    /// It has left its box in the tree and needs new neighbours.
    bool is_mover = false;
    bool is_on_ground = false;
    float kilograms = 0.0F;
    /// 1 / kilograms, and 0 for what is not free.
    float lightness = 0.0F;
    /// How easily it is turned about its own axes.
    Real3 ease;
    /// Its box in the tree.
    std::uint32_t leaf = kNone;
    /// Its touches with the land, and how many there are.
    std::uint32_t ground_row = kNone;
    std::uint32_t ground_count = 0;
    /// The next one that fell asleep together with it.
    std::uint32_t next_asleep = kNone;
    std::uint32_t sleep_group = kNone;

    [[nodiscard]] bool is_free() const { return motion == Motion::Free; }
    /// Takes part in the next step.
    [[nodiscard]] bool is_awake() const { return motion != Motion::Fixed && !is_asleep; }
};

}  // namespace vw::physics
