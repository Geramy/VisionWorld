#include <VWServer/Friends/FriendBook.hpp>

#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Terrain/LandSpot.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <algorithm>

namespace vw::server {

land::OwnFriends FriendBook::list_of(PersonId person) const {
    const auto& people = books_.people;
    const auto* self = people.people().find(person);
    land::OwnFriends all;
    if (self == nullptr) {
        return all;
    }
    all.openness = self->openness;
    for (const auto other : people.friends_of(person)) {
        const auto& friendship = *people.friendships().find(land::FriendPair::of(person, other));
        const auto* known = people.people().find(other);
        if (known == nullptr || people.has_blocked(person, other)) {
            continue;
        }
        const auto state = friendship.is_accepted          ? land::FriendState::Friends
                           : friendship.asked_by == person ? land::FriendState::YouAsked
                                                           : land::FriendState::TheyAsked;
        all.friends.push_back({.person = other,
                               .name = known->name,
                               .state = state,
                               .openness = friendship.openness_of(person)});
    }
    for (const auto other : people.blocked_by(person)) {
        all.blocked.push_back(
            {.person = other, .name = people.blocks().find({.by = person, .whom = other})->name});
    }
    return all;
}

land::FriendPresence FriendBook::presence_for(PersonId who, PersonId other,
                                              const PlayerSession* session) const {
    land::FriendPresence presence;
    if (session == nullptr || !books_.people.are_friends(who, other)) {
        return presence;
    }
    presence.is_online = true;
    const auto openness = books_.people.openness_of(other, who);
    if (openness >= land::Openness::City) {
        const auto& position = session->avatar().position();
        if (const auto* site = books_.land.sites().at(position)) {
            presence.city = site->place;
            presence.city_name =
                books_.land.cities().find(site->ground.areas().front()->city)->name;
        } else {
            // About as large as a city, so that it does not say where exactly they are.
            presence.city = land::CityPlace::facing_north(
                middle_of(LandSpot::at(position, OverviewTile::kNear).piece));
        }
    }
    if (openness >= land::Openness::Visits) {
        presence.player = session->player();
    }
    return presence;
}

bool FriendBook::are_acquainted(PersonId who, PersonId other) const {
    const auto& people = books_.people;
    return people.friendships().contains(land::FriendPair::of(who, other)) ||
           std::ranges::any_of(people.groups_of(who), [&](GroupId id) {
               const auto& members = people.groups().find(id)->members;
               return members.contains(who) && members.contains(other);
           });
}

}  // namespace vw::server
