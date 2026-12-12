#pragma once

#include <cstdint>

namespace vw::land {

/// Why a request about land was not carried out. Nothing changed.
enum class Refusal : std::uint8_t {
    NoSuchArea,
    NotYours,
    /// Someone owns this land already.
    Taken,
    /// A person's first city is free. More of them come from the marketplace.
    HasFreeCity,
    BadName,
    BadPrice,
    BadLimits,
    /// The piece has land that is not in the area, or is all of it, or is nothing.
    BadPiece,
    /// Some part of the piece would be narrower than 32 m.
    TooNarrow,
    /// The piece would not hang together.
    InPieces,
    DifferentCities,
    DifferentOwners,
    /// One is a public road and the other is not.
    DifferentUse,
    NotTouching,
    /// Someone would have no way to their land.
    NoPublicAccess,
    AlreadyOwner,
    /// A city joins states only, and a state countries only.
    WrongKind,
    AlreadyMember,
    NotMember,
    NotInvited,
    NoSuchPerson,
    Suspended,
    NoSuchDevice,
    NoSuchGroup,
    NoSuchRole,
    /// Only a head of the group may do this, and nobody to another head.
    HeadsOnly,
    /// Make someone else head of the group first.
    LastHead,
    TooMany,
    /// Nobody can give or take a right that they do not hold.
    RightNotHeld,
    /// Managing land and handing things on cannot be open to everyone.
    TooWide,
    /// Owners and managers cannot be banned from the land they run.
    RunsTheLand,
    /// The group must give its land away first.
    StillOwnsLand,
    /// Too many changes wait to be stored. Try again later.
    Busy,
    /// Another server changed the same land first.
    Overtaken,
    /// The change could not be kept, so it was not made.
    NotStored,
};

}  // namespace vw::land
