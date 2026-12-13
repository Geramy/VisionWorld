#include <VWShared/Neighbours/LoopbackPeerLink.hpp>

namespace vw::net {

LoopbackPeerLink::LoopbackPeerLink(PlayerId self, std::shared_ptr<PeerStreet> street)
    : self_(self), street_(std::move(street)), home_(std::make_shared<PeerStreet::Home>()) {
    street_->homes_[self_] = home_;
}

void LoopbackPeerLink::do_link_with(std::span<const Neighbour> neighbours) {
    home_->neighbours.clear();
    for (const auto& neighbour : neighbours) {
        home_->neighbours.insert(neighbour.player);
    }
}

bool LoopbackPeerLink::do_send(PlayerId to, ByteBuffer frame) {
    if (!home_->neighbours.contains(to)) {
        return false;
    }
    const auto found = street_->homes_.find(to);
    const auto home = found == street_->homes_.end() ? nullptr : found->second.lock();
    if (home && home->neighbours.contains(self_)) {
        if (home->inbox.size() == kMaxWaiting) {
            home->inbox.pop_front();
        }
        home->inbox.emplace_back(self_, std::move(frame));
    }
    return true;
}

}  // namespace vw::net
