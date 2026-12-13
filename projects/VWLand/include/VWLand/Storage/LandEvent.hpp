#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/Term.hpp>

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
    Admitted = 14,
    KeyReplaced = 15,
    LetGo = 16,
    CityRenamed = 17,
    ThingSentHome = 18,
    ThingsHidden = 19,
    ThingsShown = 20,
    ModelTakenAway = 21,
};

/// A line of the log of who did what. The log only grows.
struct LandEvent {
    [[nodiscard]] bool operator==(const LandEvent&) const = default;

    Time at;
    /// 0 for the operator.
    PersonId by{};
    Deed deed{};
    /// The area, group, person or thing it was done to. Of a model, who imported it.
    std::uint64_t about = 0;
};

}  // namespace vw::land
