#include <VWClientCore/Map/CityMap.hpp>

#include <algorithm>

namespace vw::client {
namespace {

CityLook look_for(land::CityUse use) {
    switch (use) {
        case land::CityUse::Free:
        case land::CityUse::PartlyFree:
            return CityLook::PartlyFree;
        case land::CityUse::Owned:
            return CityLook::Taken;
        case land::CityUse::KeptForAll:
            return CityLook::KeptForAll;
    }
    return CityLook::Taken;
}

}  // namespace

CityMap CityMap::of(const land::CityUses& uses, const std::vector<land::OwnArea>& own_land) {
    CityMap map;
    for (const auto& city : uses.cities) {
        const auto is_own = std::ranges::find(own_land, city.place, &land::OwnArea::place) != own_land.end();
        map.cities.push_back({city.place, is_own ? CityLook::Own : look_for(city.use)});
    }
    return map;
}

}  // namespace vw::client
