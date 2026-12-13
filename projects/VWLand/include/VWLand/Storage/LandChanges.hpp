#pragma once

#include <VWLand/Access/AccessList.hpp>
#include <VWLand/Areas/AreaChanges.hpp>
#include <VWLand/Models/ImportedModel.hpp>
#include <VWLand/People/PeopleChanges.hpp>
#include <VWLand/Regions/Region.hpp>
#include <VWLand/Storage/LandEvent.hpp>
#include <VWLand/Things/PlacedThing.hpp>

#include <cstdint>
#include <vector>

namespace vw::land {

/// Everything that one request changes. It is kept whole or not at all.
struct LandChanges {
    AreaChanges land;
    Changes<Region> regions;
    PeopleChanges people;
    Changes<AccessList> access;
    Changes<PlacedThing> things;
    Changes<ImportedModel> models;
    /// Those of the things that are gone which their owners did not take away themselves. They
    /// are kept for them.
    std::vector<ThingId> sent_home;
    /// The things that are gone or changed, as they were.
    std::vector<PlacedThing> things_before;
    std::vector<LandEvent> log;
    /// The last id that this server gave out.
    std::uint64_t last_id = 0;
};

}  // namespace vw::land
