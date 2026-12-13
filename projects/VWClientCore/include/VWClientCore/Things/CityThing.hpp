#pragma once

#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/Thing.hpp>

namespace vw::client {

/// A thing and the city that its place belongs to.
struct CityThing {
    [[nodiscard]] bool operator==(const CityThing&) const = default;

    land::CityPlace city{};
    things::Thing thing{};
};

}  // namespace vw::client
