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

/// High bit packed into wire/storage `hold` byte when players may physically interact with it.
inline constexpr std::uint8_t kInteractableBit = 0x80U;

[[nodiscard]] constexpr bool is_valid(Hold hold) {
    return hold == Hold::Fixed || hold == Hold::Loose || hold == Hold::Phantom;
}

[[nodiscard]] constexpr std::uint8_t pack_hold(Hold hold, bool interactable) {
    return static_cast<std::uint8_t>(static_cast<std::uint8_t>(hold) |
                                     (interactable ? kInteractableBit : 0U));
}

[[nodiscard]] constexpr Hold unpack_hold(std::uint8_t packed) {
    return Hold{static_cast<std::uint8_t>(packed & ~kInteractableBit)};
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
        return form.is_valid() && pose.is_valid() && things::is_valid(hold);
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
};

}  // namespace vw::things
