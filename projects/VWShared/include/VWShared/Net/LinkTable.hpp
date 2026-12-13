#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Net/PeerLink.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace vw::net {

/// The links of one transport, found by peer or by ticket.
class LinkTable {
public:
    void add(PeerId peer, PeerLink link);

    /// Null when the peer is gone.
    [[nodiscard]] PeerLink* find(PeerId peer);
    [[nodiscard]] std::optional<PeerId> owner_of(const UdpTicket& ticket) const;

    void drop(PeerId peer);

    /// Whether no other link comes from the machine of this peer.
    [[nodiscard]] bool is_alone_on_machine(PeerId peer) const;

    /// Drops every link for which `should_drop(peer, link)` is true.
    template <typename Predicate>
    void drop_if(Predicate&& should_drop) {
        for (auto entry = links_.begin(); entry != links_.end();) {
            const auto current = entry++;
            if (should_drop(current->first, current->second)) {
                drop(current->first);
            }
        }
    }

    /// Also counts links that are not ready.
    [[nodiscard]] std::size_t size() const { return links_.size(); }
    [[nodiscard]] std::size_t ready_count() const { return ready_count_; }

    /// Like PeerLink::heard_from, and keeps count of who is ready. The peer must exist.
    void heard_from(PeerId peer, const SocketAddress& from, TimePoint now);

    /// The peers that became ready since the last call.
    [[nodiscard]] std::vector<PeerId> take_arrived() { return std::exchange(arrived_, {}); }

    /// The peers dropped since the last call. Links that were never ready are
    /// left out, as nobody has heard of them.
    [[nodiscard]] std::vector<PeerId> take_departed() { return std::exchange(departed_, {}); }

private:
    std::map<PeerId, PeerLink> links_;
    std::map<UdpTicket, PeerId> owners_;
    std::vector<PeerId> arrived_;
    std::vector<PeerId> departed_;
    std::size_t ready_count_ = 0;
};

}  // namespace vw::net
