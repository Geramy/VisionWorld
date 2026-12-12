#pragma once

#include <cstdint>

namespace vw {

/// Raised whenever a packet changes shape or meaning. The server refuses a
/// client whose version differs.
inline constexpr std::uint32_t kProtocolVersion = 2;

}  // namespace vw
