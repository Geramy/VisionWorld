#pragma once

#include <VWLand/Areas/AreaChanges.hpp>
#include <VWLand/Areas/CityGround.hpp>
#include <VWLand/Core/Shelf.hpp>
#include <VWLand/Geometry/GroundBox.hpp>

#include <cstddef>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

namespace vw::land {

/// Who owns which land. It holds what the rules decided and decides nothing itself.
class LandMap {
public:
    /// What lies under a box.
    struct Under {
        std::vector<const LandArea*> areas;
        bool has_unclaimed = false;
    };

    LandMap() = default;
    LandMap(const LandMap&) = delete;
    LandMap& operator=(const LandMap&) = delete;

    /// Null where nobody claimed the land, and for a position that is not valid.
    /// Takes the same short time however much land there is.
    [[nodiscard]] const LandArea* area_at(const wire::WorldPosition& position) const {
        const auto* ground = is_valid(position) ? ground_at(CityPlace::containing(position)) : nullptr;
        return ground == nullptr ? nullptr : ground->at(Tile::containing(position));
    }

    [[nodiscard]] Under under(const GroundBox& box) const;

    [[nodiscard]] const CityGround* ground_at(const CityPlace& place) const {
        const auto found = grounds_.find(place);
        return found == grounds_.end() ? nullptr : &found->second;
    }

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
    std::unordered_map<CityPlace, CityGround, KeyHash> grounds_;
    std::unordered_map<PersonId, std::size_t, KeyHash> founded_;
    std::unordered_map<DeviceKey, std::size_t, KeyHash> founded_on_;
    std::multiset<Time> founded_at_;
    std::map<LandOwner, std::set<AreaId>> owned_;
};

}  // namespace vw::land
