#include <VWServer/Presence/Doorkeeper.hpp>

#include <algorithm>

namespace vw::server {

std::vector<PeerId> Doorkeeper::arrived(PeerId peer, const std::string& origin) {
    if (knows(peer) || farewells_.contains(peer)) {
        return {};
    }
    if (is_limited(origin) && connections_by_origin_[origin] >= max_per_device_) {
        return {peer};
    }
    visitors_.emplace(peer, Visitor{origin, open_for_, false, {}});
    ++connections_by_origin_[origin];
    if (visitors_.size() - player_count_ <= max_guests_) {
        return {};
    }
    const auto oldest = std::ranges::find_if(
        visitors_, [](const auto& entry) { return !entry.second.is_player; });
    return {oldest->first};
}

bool Doorkeeper::awaits_proof(PeerId peer) const {
    const auto found = visitors_.find(peer);
    return found != visitors_.end() && !found->second.is_player && !found->second.person;
}

void Doorkeeper::recognise(PeerId guest, const PersonKey& person) {
    visitors_.at(guest).person = person;
}

std::optional<PersonKey> Doorkeeper::person_of(PeerId peer) const {
    const auto found = visitors_.find(peer);
    return found == visitors_.end() ? std::nullopt : found->second.person;
}

std::vector<PeerId> Doorkeeper::earlier_visits_of(PeerId peer) const {
    const auto& self = visitors_.at(peer);
    std::vector<PeerId> earlier;
    for (const auto& [other, visitor] : visitors_) {
        if (other != peer && visitor.is_player && self.person && visitor.person == self.person) {
            earlier.push_back(other);
        }
    }
    return earlier;
}

bool Doorkeeper::admits(PeerId guest, TimePoint now) {
    auto& visitor = visitors_.at(guest);
    if ((max_players_ > 0 && player_count_ >= max_players_) ||
        (is_limited(visitor.origin) && !arrival_limit_.allows(visitor.origin, now))) {
        return false;
    }
    visitor.is_player = true;
    ++player_count_;
    return true;
}

void Doorkeeper::left(PeerId peer) {
    farewells_.left(peer);
    const auto found = visitors_.find(peer);
    if (found == visitors_.end()) {
        return;
    }
    player_count_ -= found->second.is_player ? 1 : 0;
    const auto connections = connections_by_origin_.find(found->second.origin);
    if (--connections->second == 0) {
        connections_by_origin_.erase(connections);
    }
    visitors_.erase(found);
}

std::vector<PeerId> Doorkeeper::late_guests(TimePoint now) {
    open_for_ += std::min<Duration>(now - last_step_at_, kLongestStep);
    last_step_at_ = now;
    auto late = farewells_.due(now);
    for (const auto& [peer, visitor] : visitors_) {
        if (!visitor.is_player && open_for_ - visitor.arrived_at > hello_timeout_) {
            late.push_back(peer);
        }
    }
    return late;
}

}  // namespace vw::server
