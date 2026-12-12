#pragma once

#include <VWLand/Core/Term.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>

namespace vw::land {

/// Values are stored: never reuse or renumber one.
enum class Deed : std::uint8_t {
    Claimed = 1,
    Split = 2,
    Merged = 3,
    Transferred = 4,
    Offered = 5,
    UseChanged = 6,
    LimitsChanged = 7,
    RightsChanged = 8,
    RegionChanged = 9,
    GroupChanged = 10,
    AccountAdded = 11,
    AccountSuspended = 12,
    AccountRemoved = 13,
    DeviceLinked = 14,
    /// Names the person, as the device has no number.
    DeviceUnlinked = 15,
};

/// A line of the log of who did what. The log only grows.
struct LandEvent {
    [[nodiscard]] bool operator==(const LandEvent&) const = default;

    Time at;
    /// 0 for the operator.
    PersonId by{};
    Deed deed{};
    /// The area, group or person it was done to.
    std::uint64_t about = 0;
};

}  // namespace vw::land
