#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/ThingForm.hpp>
#include <VWShared/Things/ThingPlace.hpp>
#include <VWShared/Things/ThingTurn.hpp>

#include <cstdint>

namespace vw::things {

/// Whether a thing stays where it was put. Values are stored: never reuse or renumber one.
enum class Hold : std::uint8_t {
    Fixed = 0,
    Loose = 1,
    Phantom = 2,
};

/// How a thing collides with players and dynamic bodies. Packed in bits 4..5 of wire `hold`.
enum class CollisionShape : std::uint8_t {
    Auto = 0,  ///< Actual triangle mesh BVH for imported models, primitive shape otherwise.
    Box = 1,   ///< Oriented bounding box.
    Mesh = 2,  ///< Explicit triangle mesh BVH (falls back to primitive when no model).
};

/// Bit layout packed into wire/storage `hold` byte:
///   bits 0..3: Hold (Fixed=0, Loose=1, Phantom=2)
///   bits 4..5: CollisionShape (Auto=0, Box=1, Mesh=2)
///   bit 7:     interactable
inline constexpr std::uint8_t kHoldMask = 0x0FU;
inline constexpr std::uint8_t kCollisionShift = 4U;
inline constexpr std::uint8_t kCollisionMask = 0x30U;
inline constexpr std::uint8_t kInteractableBit = 0x80U;

[[nodiscard]] constexpr bool is_valid(Hold hold) {
    return hold == Hold::Fixed || hold == Hold::Loose || hold == Hold::Phantom;
}

[[nodiscard]] constexpr bool is_valid(CollisionShape shape) {
    return shape == CollisionShape::Auto || shape == CollisionShape::Box ||
           shape == CollisionShape::Mesh;
}

[[nodiscard]] constexpr std::uint8_t pack_hold(Hold hold, bool interactable,
                                               CollisionShape collision = CollisionShape::Auto) {
    return static_cast<std::uint8_t>(
        (static_cast<std::uint8_t>(hold) & kHoldMask) |
        ((static_cast<std::uint8_t>(collision) << kCollisionShift) & kCollisionMask) |
        (interactable ? kInteractableBit : 0U));
}

[[nodiscard]] constexpr Hold unpack_hold(std::uint8_t packed) {
    return Hold{static_cast<std::uint8_t>(packed & kHoldMask)};
}

[[nodiscard]] constexpr CollisionShape unpack_collision(std::uint8_t packed) {
    return CollisionShape{static_cast<std::uint8_t>((packed & kCollisionMask) >> kCollisionShift)};
}

[[nodiscard]] constexpr bool unpack_interactable(std::uint8_t packed) {
    return (packed & kInteractableBit) != 0U;
}

struct ThingPose {
    [[nodiscard]] bool is_valid() const { return place.is_valid() && turn.is_valid(); }
    [[nodiscard]] bool operator==(const ThingPose&) const = default;

    ThingPlace place{};
    ThingTurn turn{};
};

/// Something that a person put on land, as everyone sees it.
struct Thing {
    using Key = ThingId;

    [[nodiscard]] ThingId key() const { return id; }
    [[nodiscard]] bool is_valid() const {
        return form.is_valid() && pose.is_valid() && things::is_valid(hold) &&
               things::is_valid(collision);
    }
    [[nodiscard]] bool operator==(const Thing&) const = default;

    ThingId id{};
    ThingForm form{};
    ThingPose pose{};
    Hold hold = Hold::Fixed;
    /// Whether players can physically grab or manipulate this object with their hands.
    bool interactable = false;
    /// Whose it is, also on land of someone else.
    PersonId owner{};
    /// How this object collides (Auto uses actual triangle mesh BVH for imported models).
    CollisionShape collision = CollisionShape::Auto;
};

}  // namespace vw::things
