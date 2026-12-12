#include <VWShared/Net/WaitingRoom.hpp>

#include <ranges>

namespace vw::net {

bool WaitingRoom::has_room(TimePoint now) const {
    return guests_.size() < kMaxWaiting || now - guests_.begin()->second.came_at >= kGrace;
}

std::optional<PeerId> WaitingRoom::add(PeerId peer, const SocketAddress& tcp_peer, TimePoint now) {
    guests_.emplace(peer, Guest{tcp_peer, now, {}});
    if (guests_.size() <= kMaxWaiting) {
        return std::nullopt;
    }
    const auto oldest = guests_.begin()->first;
    guests_.erase(guests_.begin());
    return oldest;
}

std::vector<PeerId> WaitingRoom::too_many_from_one_host() const {
    std::vector<PeerId> surplus;
    std::map<std::string, std::size_t> newer;
    for (const auto& [peer, guest] : guests_ | std::views::reverse) {
        if (!guest.host.empty() && ++newer[guest.host] > kMaxFromOneHost) {
            surplus.push_back(peer);
        }
    }
    return surplus;
}

}  // namespace vw::net
