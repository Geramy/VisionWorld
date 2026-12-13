#pragma once

#include <VWShared/Neighbours/IPeerLink.hpp>
#include <VWShared/Neighbours/PeerStreet.hpp>

#include <cstddef>
#include <memory>
#include <span>
#include <utility>

namespace vw::net {

/// Links players in one process, for tests and bots. Not thread-safe.
class LoopbackPeerLink : public IPeerLink<LoopbackPeerLink> {
public:
    LoopbackPeerLink(PlayerId self, std::shared_ptr<PeerStreet> street);

private:
    friend class IPeerLink<LoopbackPeerLink>;

    /// When more wait, the oldest are lost.
    static constexpr std::size_t kMaxWaiting = 256;

    void do_link_with(std::span<const Neighbour> neighbours);
    bool do_send(PlayerId to, ByteBuffer frame);

    template <typename Handler>
    void do_poll(Handler& handler) {
        for (const auto& [from, frame] : std::exchange(home_->inbox, {})) {
            if (home_->neighbours.contains(from)) {
                handler(from, ByteView{frame});
            }
        }
    }

    PlayerId self_;
    std::shared_ptr<PeerStreet> street_;
    std::shared_ptr<PeerStreet::Home> home_;
};

}  // namespace vw::net
