#include <VWLand/Regions/RegionMap.hpp>

namespace vw::land {

const Region* RegionMap::region_of(AreaId member) const {
    const auto found = region_of_.find(member);
    return found == region_of_.end() ? nullptr : regions_.find(found->second);
}

bool RegionMap::is_within(AreaId area, AreaId region) const {
    if (area == region) {
        return true;
    }
    const auto* around = region_of(area);
    return around != nullptr && is_within(around->id, region);
}

void RegionMap::apply(const Changes<Region>& changes) {
    const auto forget_members = [this](AreaId id) {
        if (const auto* region = regions_.find(id)) {
            for (const auto member : region->members) {
                region_of_.erase(member);
            }
        }
    };
    // First all the old members, as one may move from one region to the next.
    for (const auto& region : changes.put) {
        forget_members(region.id);
    }
    for (const auto id : changes.gone) {
        forget_members(id);
    }
    regions_.apply(changes);
    for (const auto& region : changes.put) {
        for (const auto member : region.members) {
            region_of_.insert_or_assign(member, region.id);
        }
    }
}

}  // namespace vw::land
