#include <VWServer/Chat/NearbyChat.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <utility>

namespace vw::server {

bool NearbyChat::say(chat::Message message, const PlayerSession& speaker,
                     const SessionTable& sessions, const land::People& people) {
    if (waiting_copies_ >= rules_.most_waiting_copies) {
        return false;
    }
    std::vector<std::pair<PeerId, PersonId>> readers;
    const auto& here = speaker.avatar().position();
    for (const auto& [peer, session] : sessions) {
        const auto who = session.person();
        if (peer != speaker.peer() &&
            length(offset_between(here, session.avatar().position())) <= rules_.nearby_metres &&
            !people.has_blocked(who, speaker.person()) &&
            !people.has_blocked(speaker.person(), who)) {
            readers.emplace_back(peer, who);
        }
    }
    if (!readers.empty()) {
        waiting_copies_ += readers.size();
        waiting_.push_back({std::move(message), std::move(readers)});
    }
    return true;
}

}  // namespace vw::server
