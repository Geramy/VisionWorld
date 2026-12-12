#pragma once

#include <cstdint>

namespace vw::packets {

/// First byte of every frame. Each category has its own range, listed in
/// docs/Packets.md. Values are part of the protocol: never reuse or renumber one.
enum class PacketId : std::uint8_t {
    // Session
    Hello = 0x01,
    Welcome = 0x02,

    // Movement
    Move = 0x10,
};

}  // namespace vw::packets
