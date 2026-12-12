#pragma once

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// One of the buttons at the side of the view, as it looks in a frame.
struct ButtonLook {
    /// Its place in SideButtons::kAll.
    std::size_t number = 0;
    /// From 0 to 1, while a pinch is on it.
    float pressed = 0.0F;
    /// What waits behind it. 0 shows nothing.
    std::uint32_t count = 0;
};

}  // namespace vw::client
