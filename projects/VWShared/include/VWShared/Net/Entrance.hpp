#pragma once

#include <VWShared/Net/LinkTable.hpp>
#include <VWShared/Net/TcpListener.hpp>
#include <VWShared/Net/WaitingRoom.hpp>

#include <cstdint>
#include <utility>

namespace vw::net {

/// Where clients connect. Each gets a ticket, and waits until it comes back in a datagram.
class Entrance {
public:
    explicit Entrance(TcpListener listener) : listener_(std::move(listener)) {}

    /// Adds those who have connected to `links`, and drops the ones that keep others
    /// out. `network` tells hosts apart, as UdpSocket does.
    template <typename Datagrams>
    void take_in(LinkTable& links, const Datagrams& network, TimePoint now) {
        waiting_.keep_if([&](PeerId peer) {
            const auto* link = links.find(peer);
            return link != nullptr && !link->is_ready();
        });
        take_in_all(links, now);
        for (const auto peer : waiting_.too_many_from_one_host(network)) {
            links.drop(peer);
        }
    }

private:
    void take_in_all(LinkTable& links, TimePoint now);

    TcpListener listener_;
    WaitingRoom waiting_;
    /// Never reused, so a newcomer cannot be taken for someone who left.
    std::uint64_t next_client_ = 1;
};

}  // namespace vw::net
