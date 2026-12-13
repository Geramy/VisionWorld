#pragma once

#include <VWLand/Areas/AreaChanges.hpp>
#include <VWLand/Areas/CityIndex.hpp>
#include <VWLand/Core/Shelf.hpp>

#include <cstddef>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace vw::land {

/// Who owns which land. It holds what the rules decided and decides nothing itself.
class LandMap {
public:
    LandMap() = default;
    LandMap(const LandMap&) = delete;
    LandMap& operator=(const LandMap&) = delete;

    /// Null where nobody claimed the land, and for a position that is not valid.
    /// Takes the same short time however much land there is.
    [[nodiscard]] const LandArea* area_at(const wire::WorldPosition& position) const {
        const auto* site = is_valid(position) ? sites_.at(position) : nullptr;
        return site == nullptr ? nullptr : site->area_at(position);
    }

    [[nodiscard]] const CityGround* ground_at(const CityPlace& place) const {
        const auto* site = sites_.find(place);
        return site == nullptr ? nullptr : &site->ground;
    }

    /// Where the claimed cities are.
    [[nodiscard]] const CityIndex& sites() const { return sites_; }
    /// The places of all cities that a new one at `position` could get in the way of.
    [[nodiscard]] std::vector<CityPlace> places_near(const wire::WorldPosition& position) const;

    [[nodiscard]] const Shelf<City>& cities() const { return cities_; }
    [[nodiscard]] const Shelf<LandArea>& areas() const { return areas_; }

    [[nodiscard]] const std::set<AreaId>& owned_by(const LandOwner& owner) const;

    /// How many cities this person claimed, or someone on this headset.
    [[nodiscard]] std::size_t founded_by(PersonId person) const;
    [[nodiscard]] std::size_t founded_on(const DeviceKey& device) const;
    /// How many were claimed after `time`.
    [[nodiscard]] std::size_t founded_since(Time time) const;

    void apply(const AreaChanges& changes);

private:
    void put(const LandArea& area);
    void remove(AreaId area);
    void forget_owner(AreaId area);
    void forget_founding(AreaId city);

    Shelf<City> cities_;
    Shelf<LandArea> areas_;
    /// Points into `areas_`.
    CityIndex sites_;
    std::unordered_map<PersonId, std::size_t, KeyHash> founded_;
    std::unordered_map<DeviceKey, std::size_t, KeyHash> founded_on_;
    std::multiset<Time> founded_at_;
    std::map<LandOwner, std::set<AreaId>> owned_;
};

}  // namespace vw::land
