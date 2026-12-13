#include <VWServer/Looks/LookDesk.hpp>

#include <VWLand/Office/ModelUse.hpp>

#include <memory>
#include <optional>
#include <set>
#include <utility>

namespace vw::server {
namespace {

bool is_same(const PlayerSession::Look& one, const std::optional<avatar::AvatarLook>& other) {
    return one == nullptr ? !other : other && *one == *other;
}

}  // namespace

PlayerSession::Look LookDesk::look_of(PersonId person, const land::LandBooks& books) {
    auto look = land::ModelUse{books}.look_of(person);
    return look ? std::make_shared<const avatar::AvatarLook>(*std::move(look)) : nullptr;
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
    const land::ModelUse seen{books};
    std::vector<PeerId> peers;
    for (const auto& [peer, session] : sessions) {
        const auto person = session.person();
        if (person != PersonId{} && (!changes || changed.contains(person)) &&
            !is_same(session.look(), seen.look_of(person))) {
            peers.push_back(peer);
        }
    }
    return peers;
}

}  // namespace vw::server
