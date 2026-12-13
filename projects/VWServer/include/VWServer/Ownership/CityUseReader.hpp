#pragma once

#include <VWLand/Areas/LandMap.hpp>
#include <VWShared/Land/CityUses.hpp>

namespace vw::server {

/// Reads which cities are free, for maps.
class CityUseReader {
public:
    /// `land` must outlive this. Nobody can have the city `kept_for_all`.
    CityUseReader(const land::LandMap& land, const land::CityPlace& kept_for_all)
        : land_(land), kept_for_all_(kept_for_all) {}

    /// The cities with their middles at most so many metres from a valid place.
    [[nodiscard]] land::CityUses read(const wire::WorldPosition& around, double metres) const;

private:
    [[nodiscard]] land::CityUse use_of(const land::CitySite& site) const;

    const land::LandMap& land_;
    land::CityPlace kept_for_all_;
};

}  // namespace vw::server
