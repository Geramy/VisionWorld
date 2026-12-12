#pragma once

#include <array>
#include <cstdint>

namespace vw {

/// The public Ed25519 key of a device. It stays the same until the app is deleted.
using DeviceKey = std::array<std::uint8_t, 32>;

}  // namespace vw
