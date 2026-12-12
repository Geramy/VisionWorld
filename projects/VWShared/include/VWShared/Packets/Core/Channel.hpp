#pragma once

#include <cstdint>

namespace vw::packets {

/// How a packet travels. The names of IVWUdpPacket and IVWTcpPacket describe
/// this behaviour; the transport decides which sockets carry it.
enum class Channel : std::uint8_t {
    Unreliable,  ///< Latest wins. May be lost, late or dropped when stale.
    Reliable,    ///< Arrives once and in order.
};

}  // namespace vw::packets
