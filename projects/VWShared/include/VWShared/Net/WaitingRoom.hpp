#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <chrono>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace vw::net {

/// The connections that have not shown their ticket yet. Anyone can open them without
/// ever going on, so they must not keep others out.
class WaitingRoom {
public:
    static constexpr std::size_t kMaxWaiting = 128;
    /// One device needs a single one. The others may be left from failed attempts.
    static constexpr std::size_t kMaxFromOneHost = 8;
    /// Time enough to show a ticket. Until then nobody goes to make room.
    static constexpr std::chrono::milliseconds kGrace{1'000};

    /// False when it is full of people who have only just come.
    [[nodiscard]] bool has_room(TimePoint now) const;

    /// Returns who has to go to make room, if anyone.
    [[nodiscard]] std::optional<PeerId> add(PeerId peer, const SocketAddress& tcp_peer,
                                            TimePoint now);

    /// Forgets everyone for whom `still_waits(peer)` is false.
    template <typename StillWaits>
    void keep_if(const StillWaits& still_waits) {
        std::erase_if(guests_, [&](const auto& entry) { return !still_waits(entry.first); });
    }

    /// Those who must go because too many came from the same host since. `network` tells
    /// the hosts apart, as UdpSocket does.
    template <typename Datagrams>
    [[nodiscard]] std::vector<PeerId> too_many_from_one_host(const Datagrams& network) {
        for (auto& [peer, guest] : guests_) {
            if (guest.host.empty()) {
                guest.host = network.host_of(guest.tcp_peer);
            }
        }
        return too_many_from_one_host();
    }

private:
    struct Guest {
        SocketAddress tcp_peer;
        TimePoint came_at;
        /// Empty while nobody can tell.
        std::string host;
    };

    [[nodiscard]] std::vector<PeerId> too_many_from_one_host() const;

    /// The oldest first, as numbers only grow.
    std::map<PeerId, Guest> guests_;
};

}  // namespace vw::net
