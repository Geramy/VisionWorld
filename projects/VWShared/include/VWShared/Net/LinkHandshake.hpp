#pragma once

#include <VWShared/Net/PeerLink.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <chrono>
#include <optional>

namespace vw::net {

/// How a client begins: it connects over TCP and is given a ticket.
class LinkHandshake {
public:
    /// Nothing when the server does not give a ticket in time.
    [[nodiscard]] static std::optional<PeerLink> with(const SocketAddress& server,
                                                      std::chrono::milliseconds timeout);
};

}  // namespace vw::net
