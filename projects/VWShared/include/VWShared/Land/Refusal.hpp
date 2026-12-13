#pragma once

#include <cstdint>

namespace vw::land {

/// Why a request was not carried out. Nothing changed. Values are part of the
/// protocol: add new ones at the end.
enum class Refusal : std::uint8_t {
    NoSuchArea,
    NotYours,
    /// Someone owns this land already.
    Taken,
    /// This person, or someone on this headset, has their free city. More of them come
    /// from the marketplace.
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
    /// Many cities were claimed just now. Try again in an hour.
    NoFreeCitiesNow,
    /// Newcomers arrive here, so nobody can have it.
    KeptForAll,
    /// Wait a moment before asking again.
    TooOften,
    /// The one who asks blocked this person, and has to end that first.
    YouBlocked,
    /// This is for good, so it has to be asked for again a moment later.
    AskedOnce,
    /// Nobody can wear it, or this person cannot.
    NoSuchItem,
    /// There is no such folder or item in the inventory, or not any more.
    NoSuchEntry,
    /// Everyone has this folder, and it stays as it is.
    HomeFolder,
    /// A folder cannot go into itself.
    IntoItself,
    /// Folders would lie too deep in each other.
    TooDeep,
    /// Take it out of the trash first.
    InTrash,
    /// This kind of item cannot have such a content.
    BadContent,
    /// The owner of the land lets this person not do that there.
    NotAllowedHere,
    /// Higher above the ground than the city allows.
    TooHigh,
    /// Some of it would reach out of the city.
    OverTheEdge,
    /// This piece of land holds as much as it can.
    LandIsFull,
    NoSuchThing,
    /// A shape, size or place that nothing can have.
    BadThing,
    /// Nobody can build that far from where they are.
    TooFarAway,
    /// This person has as many files in the world as one may have, or imported many today.
    ImportedEnough,
    /// Those who run the world took this file away.
    TakenAway,
    /// Other cities are too close for another one.
    NoRoomForCity,
};
inline constexpr auto kLastRefusal = Refusal::NoRoomForCity;

}  // namespace vw::land
