#pragma once

#include <VWClientCore/Neighbours/NeighbourLink.hpp>
#include <VWShared/Neighbours/IPeerLink.hpp>

#include <memory>
#include <set>
#include <span>
#include <utility>

namespace vw::client {

/// Reaches neighbours by way of the world server, where the network cannot join two
/// devices directly.
class ServedPeerLink : public net::IPeerLink<ServedPeerLink> {
public:
    explicit ServedPeerLink(std::shared_ptr<NeighbourLink> link) : link_(std::move(link)) {}

private:
    friend class net::IPeerLink<ServedPeerLink>;

    void do_link_with(std::span<const net::Neighbour> neighbours) {
        neighbours_.clear();
        for (const auto& neighbour : neighbours) {
            neighbours_.insert(neighbour.player);
        }
    }

    bool do_send(PlayerId to, ByteBuffer frame) {
        return neighbours_.contains(to) && link_->to_neighbours.post({to, std::move(frame)});
    }

    template <typename Handler>
    void do_poll(Handler& handler) {
        while (const auto frame = link_->from_neighbours.take()) {
            if (neighbours_.contains(frame->first)) {
                handler(frame->first, ByteView{frame->second});
            }
        }
    }

    std::shared_ptr<NeighbourLink> link_;
    std::set<PlayerId> neighbours_;
};

}  // namespace vw::client
