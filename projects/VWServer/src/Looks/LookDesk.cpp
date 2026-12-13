#include <VWServer/Looks/LookDesk.hpp>

#include <memory>
#include <set>

namespace vw::server {
namespace {

/// Null for someone who has not chosen.
const avatar::AvatarLook* chosen_by(PersonId id, const land::LandBooks& books) {
    const auto* person = books.people.people().find(id);
    return person != nullptr && person->look ? &*person->look : nullptr;
}

bool is_same(const avatar::AvatarLook* one, const avatar::AvatarLook* other) {
    return one == other || (one != nullptr && other != nullptr && *one == *other);
}

}  // namespace

PlayerSession::Look LookDesk::look_of(PersonId person, const land::LandBooks& books) {
    const auto* look = chosen_by(person, books);
    return look == nullptr ? nullptr : std::make_shared<const avatar::AvatarLook>(*look);
}

std::vector<PeerId> LookDesk::concerned(const std::optional<land::LandChanges>& changes,
                                        const land::LandBooks& books,
                                        const SessionTable& sessions) {
    std::set<PersonId> changed;
    if (changes) {
        for (const auto& person : changes->people.people.put) {
            changed.insert(person.id);
        }
        if (changed.empty()) {
            return {};
        }
    }
    std::vector<PeerId> peers;
    for (const auto& [peer, session] : sessions) {
        const auto person = session.person();
        if (person != PersonId{} && (!changes || changed.contains(person)) &&
            !is_same(session.look().get(), chosen_by(person, books))) {
            peers.push_back(peer);
        }
    }
    return peers;
}

}  // namespace vw::server
