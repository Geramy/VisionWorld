#include <VWServer/World/SessionTable.hpp>

namespace vw::server {

PlayerSession& SessionTable::join(PeerId peer, const std::string& display_name,
                                  const wire::WorldPosition& spawn, TimePoint now) {
    if (auto* existing = find(peer)) {
        return *existing;
    }
    const PlayerId player{next_player_++};
    auto slot = sessions_.size();
    if (!free_slots_.empty()) {
        slot = free_slots_.back();
        free_slots_.pop_back();
    }
    auto& joined =
        sessions_.emplace(peer, PlayerSession{player, peer, display_name, spawn, now, slot})
            .first->second;
    crowd_.put(joined);
    return joined;
}

bool SessionTable::leave(PeerId peer) {
    const auto entry = sessions_.find(peer);
    if (entry == sessions_.end()) {
        return false;
    }
    crowd_.remove(entry->second);
    free_slots_.push_back(entry->second.slot());
    sessions_.erase(entry);
    return true;
}

PlayerSession* SessionTable::find(PeerId peer) {
    const auto entry = sessions_.find(peer);
    return entry == sessions_.end() ? nullptr : &entry->second;
}

PlayerSession* SessionTable::hear(PeerId peer, TimePoint now) {
    auto* session = find(peer);
    if (session != nullptr) {
        session->heard_at(now);
    }
    return session;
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
