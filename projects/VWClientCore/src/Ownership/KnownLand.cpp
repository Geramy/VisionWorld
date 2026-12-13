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
    // The server tells about nine cities at a time and sends again what comes back into
    // view, so what is further than that from any of them would only grow old.
    std::erase_if(cities_, [&](const auto& known) {
        return std::abs(std::int64_t{known.first.x} - place.x) > 2 ||
               std::abs(std::int64_t{known.first.z} - place.z) > 2;
    });
    cities_.insert_or_assign(place, packet.plan());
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
