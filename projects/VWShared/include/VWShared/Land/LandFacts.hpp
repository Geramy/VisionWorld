#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/ActionSet.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/LandOptions.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Land/Tile.hpp>

#include <cstdint>
#include <optional>

namespace vw::land {

/// Values are part of the protocol: add new ones at the end.
enum class LandState : std::uint8_t {
    /// It has no owner.
    Free,
    Owned,
    /// Everyone may always walk there.
    Road,
    /// It has an owner who does not let the asking person in.
    Closed,
};

/// A piece of land as one person may know and use it at one moment.
struct LandFacts {
    [[nodiscard]] bool operator==(const LandFacts&) const = default;

    CityPlace city{};
    Tile tile{};
    /// Empty when nobody has claimed the city.
    std::optional<AreaId> area{};
    LandState state = LandState::Free;
    ActionSet actions{};
    LandOptions options{};
    /// Why the person cannot claim land that is free. Empty when they can, and for land
    /// that is not.
    std::optional<Refusal> claim_refusal{};
};

}  // namespace vw::land
