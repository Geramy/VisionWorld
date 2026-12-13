#include <VWShared/Net/LinkTable.hpp>

#include <algorithm>

namespace vw::net {

void LinkTable::add(PeerId peer, PeerLink link) {
    owners_.emplace(link.ticket(), peer);
    links_.emplace(peer, std::move(link));
}

PeerLink* LinkTable::find(PeerId peer) {
    const auto found = links_.find(peer);
    return found == links_.end() ? nullptr : &found->second;
}

std::optional<PeerId> LinkTable::owner_of(const UdpTicket& ticket) const {
    const auto found = owners_.find(ticket);
    return found == owners_.end() ? std::nullopt : std::optional{found->second};
}

void LinkTable::drop(PeerId peer) {
    const auto found = links_.find(peer);
    if (found == links_.end()) {
        return;
    }
    if (found->second.is_ready()) {
        --ready_count_;
        departed_.push_back(peer);
    }
    owners_.erase(found->second.ticket());
    links_.erase(found);
}

bool LinkTable::is_alone_on_machine(PeerId peer) const {
    const auto found = links_.find(peer);
    if (found == links_.end() || !found->second.udp_address()) {
        return false;
    }
    const auto& here = *found->second.udp_address();
    return std::ranges::count_if(links_, [&](const auto& entry) {
               const auto& address = entry.second.udp_address();
               return address && address->is_same_host(here);
           }) == 1;
}

void LinkTable::heard_from(PeerId peer, const SocketAddress& from, TimePoint now) {
    auto& link = links_.at(peer);
    if (!link.is_ready()) {
        ++ready_count_;
        arrived_.push_back(peer);
    }
    link.heard_from(from, now);
}

}  // namespace vw::net
