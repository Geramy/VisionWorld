#include <VWClientCore/Map/CityMap.hpp>

#include <algorithm>

namespace vw::client {
namespace {

CityLook look_for(land::CityUse use) {
    switch (use) {
        case land::CityUse::Free:
            return CityLook::Free;
        case land::CityUse::PartlyFree:
            return CityLook::PartlyFree;
        case land::CityUse::Owned:
            return CityLook::Taken;
        case land::CityUse::KeptForAll:
            return CityLook::KeptForAll;
    }
    return CityLook::Unknown;
}

}  // namespace

CityMap::CityMap(const land::CityUses& uses, const std::vector<land::OwnArea>& own_land)
    : square_(uses.square) {
    std::ranges::transform(uses.uses, looks_.begin(), look_for);
    for (const auto& area : own_land) {
        if (const auto index = square_.index_of(area.place)) {
            looks_[*index] = CityLook::Own;
        }
    }
}

CityLook CityMap::look_of(const land::CityPlace& place) const {
    const auto index = square_.index_of(place);
    return index ? looks_[*index] : CityLook::Unknown;
}

}  // namespace vw::client
