#include <VWLand/Areas/LandMap.hpp>

#include <VWShared/Land/CityPlacing.hpp>

#include <iterator>

namespace vw::land {

std::vector<CityPlace> LandMap::places_near(const wire::WorldPosition& position) const {
    std::vector<CityPlace> places;
    for (const auto* site : sites_.within(position, CityPlacing::kReachMetres)) {
        places.push_back(site->place);
    }
    return places;
}

std::size_t LandMap::founded_by(PersonId person) const {
    const auto found = founded_.find(person);
    return found == founded_.end() ? 0 : found->second;
}

std::size_t LandMap::founded_on(const DeviceKey& device) const {
    const auto found = founded_on_.find(device);
    return found == founded_on_.end() ? 0 : found->second;
}

std::size_t LandMap::founded_since(Time time) const {
    return static_cast<std::size_t>(
        std::distance(founded_at_.upper_bound(time), founded_at_.end()));
}

void LandMap::forget_founding(AreaId id) {
    const auto* city = cities_.find(id);
    if (city == nullptr) {
        return;
    }
    const auto count_down = [](auto& counts, const auto& key) {
        const auto found = counts.find(key);
        if (--found->second == 0) {
            counts.erase(found);
        }
    };
    count_down(founded_, city->founder);
    if (city->founded_on) {
        count_down(founded_on_, *city->founded_on);
    }
    founded_at_.erase(founded_at_.find(city->founded_at));
}

const std::set<AreaId>& LandMap::owned_by(const LandOwner& owner) const {
    static const std::set<AreaId> kNothing;
    const auto found = owned_.find(owner);
    return found == owned_.end() ? kNothing : found->second;
}

void LandMap::forget_owner(AreaId id) {
    const auto* area = areas_.find(id);
    if (area == nullptr || !area->owner) {
        return;
    }
    const auto owned = owned_.find(*area->owner);
    owned->second.erase(id);
    if (owned->second.empty()) {
        owned_.erase(owned);
    }
}

void LandMap::put(const LandArea& area) {
    forget_owner(area.id);
    sites_.put(area.place).ground.put(&areas_.put(area));
    if (area.owner) {
        owned_[*area.owner].insert(area.id);
    }
}

void LandMap::remove(AreaId id) {
    if (const auto* area = areas_.find(id)) {
        forget_owner(id);
        sites_.put(area->place).ground.remove(id);
        areas_.remove(id);
    }
}

void LandMap::apply(const AreaChanges& changes) {
    for (const auto& city : changes.cities.put) {
        forget_founding(city.id);
        cities_.put(city);
        ++founded_[city.founder];
        if (city.founded_on) {
            ++founded_on_[*city.founded_on];
        }
        founded_at_.insert(city.founded_at);
    }
    for (const auto& area : changes.areas.put) {
        put(area);
    }
    for (const auto id : changes.areas.gone) {
        remove(id);
    }
    for (const auto id : changes.cities.gone) {
        if (const auto* city = cities_.find(id)) {
            forget_founding(id);
            sites_.remove(city->place);
            cities_.remove(id);
        }
    }
}

}  // namespace vw::land
