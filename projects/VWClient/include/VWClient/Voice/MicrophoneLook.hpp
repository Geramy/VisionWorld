#pragma once

namespace vw::client {

/// The button of the microphone as it looks in a frame.
struct MicrophoneLook {
    bool is_on = false;
    /// On for the player, though nobody hears them yet or just now.
    bool is_coming = false;
    /// From 0 to 1, as the player speaks.
    float level = 0.0F;
    /// From 0 to 1, while a pinch is on it.
    float pressed = 0.0F;
    /// From 0 to 1, how far the bar of the menu is open. Beside a folded one it is small.
    float out = 1.0F;
};

}  // namespace vw::client
