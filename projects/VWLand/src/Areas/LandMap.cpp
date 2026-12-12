#include <VWLand/Areas/LandMap.hpp>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <limits>

namespace vw::land {
namespace {

/// Rounds down, also below zero.
std::int64_t city_of(std::int64_t tile) {
    return (tile - (tile < 0 ? Tile::kPerSide - 1 : 0)) / Tile::kPerSide;
}

bool is_on_the_map(std::int64_t city) {
    using Limits = std::numeric_limits<std::int32_t>;
    return city >= Limits::min() && city <= Limits::max();
}

/// The tile in `city` nearest to a tile of the world.
std::int32_t nearest_in(std::int64_t city, std::int64_t tile) {
    return static_cast<std::int32_t>(
        std::clamp<std::int64_t>(tile - city * Tile::kPerSide, 0, Tile::kPerSide - 1));
}

}  // namespace

LandMap::Under LandMap::under(const GroundBox& box) const {
    Under result;
    for (auto z = city_of(box.low_z); z <= city_of(box.high_z); ++z) {
        for (auto x = city_of(box.low_x); x <= city_of(box.high_x); ++x) {
            const auto* ground = is_on_the_map(x) && is_on_the_map(z)
                                     ? ground_at({.x = static_cast<std::int32_t>(x),
                                                  .z = static_cast<std::int32_t>(z)})
                                     : nullptr;
            if (ground == nullptr) {
                result.has_unclaimed = true;
                continue;
            }
            const auto found =
                ground->between({.x = nearest_in(x, box.low_x), .z = nearest_in(z, box.low_z)},
                                {.x = nearest_in(x, box.high_x), .z = nearest_in(z, box.high_z)});
            result.areas.insert(result.areas.end(), found.begin(), found.end());
        }
    }
    return result;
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
    grounds_[area.place].put(&areas_.put(area));
    if (area.owner) {
        owned_[*area.owner].insert(area.id);
    }
}

void LandMap::remove(AreaId id) {
    if (const auto* area = areas_.find(id)) {
        forget_owner(id);
        grounds_[area->place].remove(id);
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
            grounds_.erase(city->place);
            cities_.remove(id);
        }
    }
}

}  // namespace vw::land
