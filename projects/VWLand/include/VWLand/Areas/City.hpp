#pragma once

#include <VWLand/Areas/CityLimits.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::land {

/// A whole sector that was claimed. Whoever owns the area with the same id holds
/// the city; its parcels have owners of their own.
struct City {
    using Key = AreaId;

    [[nodiscard]] AreaId key() const { return id; }
    [[nodiscard]] bool operator==(const City&) const = default;

    AreaId id{};
    CityPlace place;
    std::string name;
    /// Who claimed it, also after giving it away.
    PersonId founder{};
    CityLimits limits;
    /// The headset it was claimed on, if that was known.
    std::optional<DeviceKey> founded_on{};
    Time founded_at{};
    /// The shape of the natural ground when it was claimed. Its ground keeps that shape.
    std::uint16_t ground = 1;
};

}  // namespace vw::land
