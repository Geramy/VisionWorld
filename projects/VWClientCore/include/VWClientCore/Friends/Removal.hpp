#pragma once

#include <cstdint>

namespace vw::client {

/// How far the wish of the player is to have everything about them removed.
enum class Removal : std::uint8_t {
    None,
    /// The server has forgotten them. Their keys come next.
    Underway,
    Done,
    /// Done, but the network that leads to the world still knows this device.
    DeviceIsLeft,
};

}  // namespace vw::client
