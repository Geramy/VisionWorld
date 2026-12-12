#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <optional>
#include <string_view>

namespace vw::land {

/// The one rule that decided, in the order in which they are looked at.
enum class Reason : std::uint8_t {
    // Refused whoever owns the land
    NoSuchPerson,
    NoSuchPlace,
    Suspended,

    // Open to everyone
    OpenSky,
    PublicRoad,

    Owner,
    BannedFromCity,
    BannedFromArea,
    /// The owner is no more, so nothing here changes.
    OwnerGone,

    // Allowed by what the owner decided
    GivenToPerson,
    GivenToGroup,
    GroupRole,
    GivenToFriends,
    GivenToNeighbours,
    GivenToEveryone,

    /// Nobody owns the land: walk and look, but change nothing.
    Unclaimed,
    NotGiven,

    /// A rule above allows it, but it is too high, or the ground too low or high, for
    /// this city. That binds owners too.
    BeyondCityLimits,
};

/// Whether something is allowed, and why.
struct Answer {
    [[nodiscard]] explicit operator bool() const { return is_allowed; }
    [[nodiscard]] bool operator==(const Answer&) const = default;

    bool is_allowed = false;
    Reason reason = Reason::NotGiven;
    /// The land that decided. Empty when it was none.
    std::optional<AreaId> area;
};

/// For logs. What players read is up to the app.
[[nodiscard]] std::string_view describe(Reason reason);

}  // namespace vw::land
