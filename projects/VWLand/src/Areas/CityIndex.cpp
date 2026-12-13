#include <VWLand/Areas/CityIndex.hpp>

#include <algorithm>
#include <utility>

namespace vw::land {
namespace {

/// From the middle of a city to a corner, with what the planet bends away on the way.
constexpr auto kCornerMetres = 725.0;

globe::Place ground_under(const wire::WorldPosition& position) {
    return globe::Place::above(place_of(position).up(), 0.0);
}

}  // namespace

const CitySite* CityIndex::at(const wire::WorldPosition& position) const {
    const auto found = cubes_.find(Cube::containing(ground_under(position)));
    if (found == cubes_.end()) {
        return nullptr;
    }
    const auto city = std::ranges::find_if(
        found->second, [&](const auto* site) { return site->frame.tile_under(position).has_value(); });
    return city == found->second.end() ? nullptr : *city;
}

std::vector<const CitySite*> CityIndex::within(const wire::WorldPosition& position,
                                               double metres) const {
    const auto middle = ground_under(position);
    const auto metres_to = [&](const CitySite* site) {
        return (site->place.middle - middle).length();
    };
    std::vector<const CitySite*> found;
    const auto take = [&](const CitySite* site) {
        if (metres_to(site) <= metres) {
            found.push_back(site);
        }
    };
    const auto across = 2.0 * metres / static_cast<double>(Cube::kSizeMetres) + 2.0;
    if (across * across * across > static_cast<double>(sites_.size())) {
        std::ranges::for_each(sites_, [&](const auto& site) { take(&site.second); });
    } else {
        for_each_cube(middle, metres, [&](const Cube& cube) {
            const auto here = cubes_.find(cube);
            if (here == cubes_.end()) {
                return;
            }
            for (const auto* site : here->second) {
                // A city reaches into several cubes, but its middle is in one.
                if (Cube::containing(site->place.middle) == cube) {
                    take(site);
                }
            }
        });
    }
    // Two that are equally far away come in the same order everywhere.
    std::ranges::sort(found, {}, [&](const CitySite* site) {
        return std::pair{metres_to(site), site->place};
    });
    return found;
}

CitySite& CityIndex::put(const CityPlace& place) {
    const auto [found, is_new] = sites_.try_emplace(place, place);
    if (is_new) {
        for_each_cube(place.middle, kCornerMetres,
                      [&](const Cube& cube) { cubes_[cube].push_back(&found->second); });
    }
    return found->second;
}

void CityIndex::remove(const CityPlace& place) {
    const auto found = sites_.find(place);
    if (found == sites_.end()) {
        return;
    }
    for_each_cube(place.middle, kCornerMetres, [&](const Cube& cube) {
        const auto here = cubes_.find(cube);
        std::erase(here->second, &found->second);
        if (here->second.empty()) {
            cubes_.erase(here);
        }
    });
    sites_.erase(found);
}

}  // namespace vw::land
