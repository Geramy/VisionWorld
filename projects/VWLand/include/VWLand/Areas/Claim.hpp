#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::land {

/// Someone wants a city.
struct Claim {
    PersonId by{};
    CityPlace place;
    std::string name;
    /// The headset they wear, if that is known.
    std::optional<DeviceKey> device;
    Time now;
    /// See City.
    std::uint16_t ground = 1;
};

}  // namespace vw::land
