#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/ThingPlace.hpp>

namespace vw::things {

/// The only way from the flat frame of a city to the world and back.
class CityFrame {
public:
    explicit CityFrame(const land::CityPlace& city) : city_(city) {}

    [[nodiscard]] wire::WorldPosition world(const ThingPlace& place) const;

    /// Metres in the frame of the city, also for what lies outside it.
    [[nodiscard]] avatar::Vector3 local(const wire::WorldPosition& position) const;

private:
    land::CityPlace city_;
};

}  // namespace vw::things
