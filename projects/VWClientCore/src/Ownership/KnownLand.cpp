#include <VWClientCore/Ownership/KnownLand.hpp>

#include <cstdlib>

namespace vw::client {

void KnownLand::operator()(const packets::VWOwnLandPacket& packet) {
    if (packet.is_first()) {
        arriving_.clear();
    }
    arriving_.insert(arriving_.end(), packet.areas().begin(), packet.areas().end());
    if (packet.is_last()) {
        own_land_ = std::make_shared<const std::vector<land::OwnArea>>(
            std::exchange(arriving_, {}));
        ++own_land_changes_;
    }
}

void KnownLand::operator()(const packets::VWCityPacket& packet) {
    const auto& place = packet.plan()->place;
    // The server tells about cities within a reach and sends again what comes back into
    // view, so what cannot be in the same reach would only grow old.
    constexpr auto kTogether = 2.0 * land::CityPlan::kToldWithinMetres + 500.0;
    std::erase_if(cities_, [&](const auto& known) {
        return (known.first.middle - place.middle).length() > kTogether;
    });
    if (packet.plan()->is_claimed()) {
        cities_.insert_or_assign(place, packet.plan());
    } else {
        // Its owners let it go.
        cities_.erase(place);
    }
    ++city_changes_;
}

void KnownLand::operator()(const packets::VWOwnGroupsPacket& packet) { groups_ = packet.groups(); }

std::optional<PersonId> KnownLand::person_of(PlayerId player) const {
    const auto found = people_.find(player);
    return found == people_.end() || found->second == PersonId{} ? std::nullopt
                                                                 : std::optional{found->second};
}

std::optional<PlayerId> KnownLand::player_of(PersonId person) const {
    for (const auto& [player, known] : people_) {
        if (known == person && person != PersonId{}) {
            return player;
        }
    }
    return std::nullopt;
}

std::shared_ptr<const land::CityPlan> KnownLand::city_at(const land::CityPlace& place) const {
    const auto found = cities_.find(place);
    return found == cities_.end() ? nullptr : found->second;
}

}  // namespace vw::client
