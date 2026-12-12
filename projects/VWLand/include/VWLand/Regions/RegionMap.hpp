#pragma once

#include <VWLand/Core/Shelf.hpp>
#include <VWLand/Regions/Region.hpp>

#include <unordered_map>

namespace vw::land {

/// The states and countries, and which of them a city or state belongs to.
class RegionMap {
public:
    [[nodiscard]] const Shelf<Region>& regions() const { return regions_; }

    /// Null when the city or state belongs to none.
    [[nodiscard]] const Region* region_of(AreaId member) const;

    /// True when `area` is `region`, or is in it directly or through a state.
    [[nodiscard]] bool is_within(AreaId area, AreaId region) const;

    void apply(const Changes<Region>& changes);

private:
    Shelf<Region> regions_;
    std::unordered_map<AreaId, AreaId, KeyHash> region_of_;
};

}  // namespace vw::land
