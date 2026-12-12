#include <VWServer/World/SessionTable.hpp>

namespace vw::server {

PlayerSession& SessionTable::join(PeerId peer, const std::string& display_name,
                                  const wire::WorldPosition& spawn, TimePoint now) {
    if (auto* existing = find(peer)) {
        return *existing;
    }
    const PlayerId player{next_player_++};
    return sessions_.emplace(peer, PlayerSession{player, peer, display_name, spawn, now})
        .first->second;
}

bool SessionTable::leave(PeerId peer) {
    return sessions_.erase(peer) > 0;
}

PlayerSession* SessionTable::find(PeerId peer) {
    const auto entry = sessions_.find(peer);
    return entry == sessions_.end() ? nullptr : &entry->second;
}

std::vector<PeerId> SessionTable::peers_silent_since(TimePoint time) const {
    std::vector<PeerId> silent;
    for (const auto& [peer, session] : sessions_) {
        if (session.last_heard_at() < time) {
            silent.push_back(peer);
        }
    }
    return silent;
}

}  // namespace vw::server
