#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vw::client {

/// One of the round buttons in the view, as it looks in a frame.
struct ButtonLook {
    /// In the HUD.
    std::string_view name;
    /// An SF Symbol.
    std::string_view symbol;
    /// From 0 to 1, while a pinch is on it.
    float pressed = 0.0F;
    /// What waits behind it. 0 shows nothing.
    std::uint32_t count = 0;
};

}  // namespace vw::client
