#pragma once

#include <cstdint>

namespace vw {

/// Raised whenever a packet changes shape or meaning. The server refuses a client whose
/// version differs, and tells it so. For that VWHelloPacket and VWVersionRefusedPacket must
/// stay readable for every version.
inline constexpr std::uint32_t kProtocolVersion = 15;

}  // namespace vw
