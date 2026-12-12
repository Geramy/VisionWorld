#pragma once

#include <VWLand/Access/AccessBook.hpp>
#include <VWLand/Areas/LandMap.hpp>
#include <VWLand/People/People.hpp>
#include <VWLand/Regions/RegionMap.hpp>
#include <VWLand/Storage/LandChanges.hpp>

namespace vw::land {

/// All that is known about land and people, as it is now.
struct LandBooks {
    void apply(const LandChanges& changes) {
        people.apply(changes.people);
        land.apply(changes.land);
        regions.apply(changes.regions);
        access.apply(changes.access);
    }

    LandMap land;
    RegionMap regions;
    People people;
    AccessBook access;
};

}  // namespace vw::land
