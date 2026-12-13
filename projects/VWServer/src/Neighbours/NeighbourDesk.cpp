#include <VWServer/Neighbours/NeighbourDesk.hpp>

#include <algorithm>
#include <utility>

namespace vw::server {

void NeighbourDesk::hear(const PlayerSession& from, const packets::VWVoiceStatePacket& packet) {
    visitors_[from.peer()].voice = packet.state();
}

std::optional<PeerId> NeighbourDesk::receiver_of(const PlayerSession& from,
                                                 const packets::VWPassOnPacket& packet,
                                                 TimePoint now) {
    const auto found = visitors_.find(from.peer());
    if (!passes_on_ || found == visitors_.end() ||
        !std::ranges::binary_search(found->second.neighbours, packet.player())) {
        return std::nullopt;
    }
    auto& visitor = found->second;
    if (now - visitor.second_began >= std::chrono::seconds{1}) {
        visitor.second_began = now;
        visitor.passed_on = 0;
    }
    const auto peer = peers_.find(packet.player());
    if (peer == peers_.end() || visitor.passed_on == kPassedOnPerSecond) {
        return std::nullopt;
    }
    const auto& ear = visitors_.at(peer->second).voice;
    if (!visitor.voice || !visitor.voice->is_microphone_on || !ear || !ear->takes_voices ||
        ear->muted.contains(from.player())) {
        return std::nullopt;
    }
    ++visitor.passed_on;
    return peer->second;
}

std::vector<net::Acquaintance> NeighbourDesk::acquaintances_of(const Visitor& visitor,
                                                               const land::People& people) const {
    std::vector<net::Acquaintance> all;
    if (!joins_friends_) {
        return all;
    }
    for (const auto player : visitor.neighbours) {
        const auto peer = peers_.find(player);
        if (peer != peers_.end() &&
            people.are_friends(visitor.person, visitors_.at(peer->second).person)) {
            all.push_back({player, peer->second});
        }
    }
    return all;
}

void NeighbourDesk::look_around(const SessionTable& sessions, const land::People& people) {
    std::vector<NeighbourPicker::Candidate> candidates;
    std::map<PlayerId, PersonId> persons;
    std::map<PlayerId, std::vector<PlayerId>> neighbours;
    for (const auto& [peer, session] : sessions) {
        const auto player = session.player();
        auto& visitor = visitors_[peer];
        visitor.player = player;
        visitor.person = session.person();
        if (visitor.voice) {
            candidates.push_back(
                {player, session.avatar().position(), visitor.voice->is_microphone_on});
        }
        persons[player] = session.person();
        neighbours[player];
    }
    picker_.pick(candidates, [&](PlayerId one, PlayerId other) {
        return !people.has_blocked(persons[one], persons[other]) &&
               !people.has_blocked(persons[other], persons[one]);
    });
    // Both loops go up, so each list is in order.
    for (const auto& [one, other] : picker_.pairs()) {
        neighbours[other].push_back(one);
    }
    for (const auto& [one, other] : picker_.pairs()) {
        neighbours[one].push_back(other);
    }
    peers_.clear();
    for (auto& [peer, visitor] : visitors_) {
        auto& now = neighbours[visitor.player];
        if (!now.empty()) {
            peers_[visitor.player] = peer;
        }
        if (now != visitor.neighbours) {
            visitor.neighbours = std::move(now);
            visitor.has_news = true;
        }
    }
}

void NeighbourDesk::left(PeerId peer) {
    if (const auto found = visitors_.find(peer); found != visitors_.end()) {
        peers_.erase(found->second.player);
        visitors_.erase(found);
    }
}

}  // namespace vw::server
