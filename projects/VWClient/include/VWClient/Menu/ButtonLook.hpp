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
    /// Below it in a bar.
    std::string_view title{};
    /// From 0 to 1, while a pinch is on it.
    float pressed = 0.0F;
    /// What waits behind it. 0 shows nothing.
    std::uint32_t count = 0;
    /// From 0 to 1, how far it has slid out of the first button of a bar.
    float out = 1.0F;
    /// A switch that is on is light with a dark symbol.
    bool is_on = false;
    /// The first button of an open bar points back to the left.
    bool is_arrow = false;
};

}  // namespace vw::client
