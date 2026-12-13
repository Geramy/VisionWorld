#include <VWServer/Ownership/CityUseReader.hpp>

#include <cstddef>

namespace vw::server {

land::CityUses CityUseReader::read(const land::CitySquare& square) const {
    land::CityUses result{.square = square};
    for (std::size_t i = 0; i < result.uses.size(); ++i) {
        result.uses[i] = use_of(square.place_at(i));
    }
    return result;
}

land::CityUse CityUseReader::use_of(const land::CityPlace& place) const {
    if (place == kept_for_all_) {
        return land::CityUse::KeptForAll;
    }
    const auto* ground = land_.ground_at(place);
    if (ground == nullptr) {
        return land::CityUse::Free;
    }
    // Whoever claims the city gets what is left of it, see LandRules::claim().
    const auto* rest = land_.areas().find(ground->areas().front()->city);
    return rest->owner ? land::CityUse::Owned : land::CityUse::PartlyFree;
}

}  // namespace vw::server
