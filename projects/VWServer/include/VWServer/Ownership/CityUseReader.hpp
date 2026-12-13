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

    /// Only for a valid square.
    [[nodiscard]] land::CityUses read(const land::CitySquare& square) const;

private:
    [[nodiscard]] land::CityUse use_of(const land::CityPlace& place) const;

    const land::LandMap& land_;
    land::CityPlace kept_for_all_;
};

}  // namespace vw::server
