#pragma once

#include <cstddef>

namespace vw::packets {

/// Fits one packet on any IPv6 path: the 1280-byte minimum, less 108 bytes for
/// the outer IPv6 and UDP, WireGuard, and inner IPv4 and UDP headers, less room
/// for a relay header.
inline constexpr std::size_t kMaxDatagramBytes = 1120;
/// Each datagram starts with the ticket of the player it belongs to.
inline constexpr std::size_t kDatagramTicketBytes = 16;

inline constexpr std::size_t kMaxUnreliableFrameBytes = kMaxDatagramBytes - kDatagramTicketBytes;
inline constexpr std::size_t kMaxReliableFrameBytes = std::size_t{64} * 1024;

}  // namespace vw::packets
