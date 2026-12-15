#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/Thing.hpp>

#include <variant>

namespace vw::things {

// What a player can ask for about things. Who asks is never part of it.

/// The answer brings the id of the new thing.
struct PlaceThing {
    [[nodiscard]] bool operator==(const PlaceThing&) const = default;

    land::CityPlace city{};
    ThingForm form{};
    ThingPose pose{};
    Hold hold = Hold::Fixed;
    bool interactable = false;
    CollisionShape collision = CollisionShape::Auto;
};

/// All that it is to be, also what stays as it was. So the old state of a thing is the
/// request that takes a change back.
struct ChangeThing {
    [[nodiscard]] bool operator==(const ChangeThing&) const = default;

    ThingId thing{};
    ThingForm form{};
    ThingPose pose{};
    Hold hold = Hold::Fixed;
    bool interactable = false;
    CollisionShape collision = CollisionShape::Auto;
};

/// One's own is gone for good, that of someone else goes home to them.
struct RemoveThing {
    [[nodiscard]] bool operator==(const RemoveThing&) const = default;

    ThingId thing{};
};

using ThingRequest = std::variant<PlaceThing, ChangeThing, RemoveThing>;

}  // namespace vw::things
