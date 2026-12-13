#include <VWServer/Ownership/CityUseReader.hpp>

#include <cstddef>

namespace vw::server {

land::CityUses CityUseReader::read(const wire::WorldPosition& around, double metres) const {
    land::CityUses result;
    const auto ground = globe::Place::above(place_of(around).up(), 0.0);
    if ((kept_for_all_.middle - ground).length() <= metres) {
        result.cities.push_back({.place = kept_for_all_, .use = land::CityUse::KeptForAll});
    }
    for (const auto* site : land_.sites().within(around, metres)) {
        if (result.cities.size() == land::CityUses::kMostCities) {
            break;
        }
        if (site->place != kept_for_all_) {
            result.cities.push_back({.place = site->place, .use = use_of(*site)});
        }
    }
    return result;
}

land::CityUse CityUseReader::use_of(const land::CitySite& site) const {
    // Whoever claims the city gets what is left of it, see LandRules::claim().
    const auto* rest = land_.areas().find(site.ground.areas().front()->city);
    return rest->owner ? land::CityUse::Owned : land::CityUse::PartlyFree;
}

}  // namespace vw::server
