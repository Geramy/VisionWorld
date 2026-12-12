#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/UdpTicket.hpp>

#include <optional>

namespace vw::net {

/// What one UDP datagram holds: the ticket of the link it belongs to, then a frame.
struct Datagram {
    /// Nothing when the bytes are too short. The ticket is not checked.
    [[nodiscard]] static std::optional<Datagram> parse(ByteView bytes);

    [[nodiscard]] ByteBuffer to_bytes() const;

    /// True when it only shows that the other side is still there.
    [[nodiscard]] bool is_keep_alive() const;

    UdpTicket ticket;
    ByteView frame;
};

}  // namespace vw::net
