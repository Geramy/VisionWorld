#pragma once

#include <atomic>
#include <functional>

namespace vw::client {

/// What the menu, on the main thread, and the world, on the drawing thread, tell
/// each other.
struct MenuLink {
    /// While the menu is open the player does not walk.
    std::atomic<bool> is_open{false};
    /// The player asked to open or close the menu. Called on the drawing thread. Set it
    /// before the world opens.
    std::function<void()> on_asked = [] {};
};

}  // namespace vw::client
