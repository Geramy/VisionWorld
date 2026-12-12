#pragma once

#include <array>
#include <cstdint>

namespace vw::land {

/// The public key that a headset proves to be its own.
using DeviceKey = std::array<std::uint8_t, 32>;

}  // namespace vw::land
