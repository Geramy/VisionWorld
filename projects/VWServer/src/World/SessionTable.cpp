#include <VWServer/World/SessionTable.hpp>

#include <VWShared/Core/WaysFrom.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>

namespace vw::server {

PlayerSession& SessionTable::join(PeerId peer, const std::string& display_name,
                                  const wire::WorldPosition& spawn, TimePoint now) {
    if (auto* existing = find(peer)) {
        return *existing;
    }
    const PlayerId player{next_player_++};
    const auto slot = take_slot();
    auto& joined =
        sessions_.emplace(peer, PlayerSession{player, peer, display_name, spawn, now, slot})
            .first->second;
    crowd_.put(joined);
    return joined;
}

std::size_t SessionTable::take_slot() {
    if (free_slots_.empty()) {
        return avatar_count();
    }
    const auto slot = free_slots_.back();
    free_slots_.pop_back();
    return slot;
}

void SessionTable::request_companion(const PlayerSession& owner, bool spawn, const LandStore& land,
                                     StandingPlace::MayEnter may_enter, TimePoint now) {
    if (!spawn) {
        dismiss_companion(owner.peer());
        return;
    }
    if (companions_.contains(owner.peer())) {
        return;
    }
    constexpr float kAheadMetres = 2.5F;
    constexpr float kAroundAheadMetres = 2.0F;
    const auto& avatar = owner.avatar();
    const auto& here = avatar.position();
    const auto yaw = avatar.yaw();
    const auto ahead = moved_by(here, {-std::sin(yaw) * kAheadMetres, 0.0F, -std::cos(yaw) * kAheadMetres});
    auto nearby = StandingPlace{land, crowd_, std::move(may_enter)};
    const PlayerSession companion{{}, {}, "", here, now};
    auto place = nearby.near(ahead, companion, kAroundAheadMetres);
    if (!place) {
        place = nearby.near(here, companion, StandingPlace::kFewSteps);
    }
    if (!place) {
        return;
    }
    const auto slot = take_slot();
    auto& bot = companions_.try_emplace(owner.peer(), PlayerId{next_player_++}, PeerId{},
                                       "Lemon Bot", *place, now, slot, owner.player()).first->second;
    const auto towards_owner = WaysFrom{*place}.to(here);
    bot.face(std::atan2(-towards_owner.x(), -towards_owner.z()));
    crowd_.put(bot);
}

void SessionTable::dismiss_companion(PeerId owner) {
    const auto bot = companions_.find(owner);
    if (bot != companions_.end()) {
        crowd_.remove(bot->second);
        free_slots_.push_back(bot->second.slot());
        companions_.erase(bot);
    }
}

bool SessionTable::leave(PeerId peer) {
    dismiss_companion(peer);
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
