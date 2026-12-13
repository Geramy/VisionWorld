#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Land/Tile.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cstdint>

namespace vw::land {

/// A thing and the city that it stands in.
struct PlacedThing {
    using Key = ThingId;

    [[nodiscard]] ThingId key() const { return thing.id; }
    /// The tile under its middle, whose owner decides about it.
    [[nodiscard]] Tile tile() const {
        constexpr auto kSteps =
            static_cast<std::int32_t>(things::ThingPlace::kStepsPerMetre) * Tile::kSizeMetres;
        return {.x = thing.pose.place.x / kSteps, .z = thing.pose.place.z / kSteps};
    }
    [[nodiscard]] bool operator==(const PlacedThing&) const = default;

    things::Thing thing{};
    AreaId city{};
    /// Where the city lies.
    CityPlace place{};
    Time placed_at{};
};

}  // namespace vw::land
