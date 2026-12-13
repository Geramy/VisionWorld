#pragma once

#include <VWClient/Menu/GrownRowLink.hpp>
#include <VWClient/Voice/VoiceLink.hpp>
#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Menu/PageCounts.hpp>

#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace vw::client {

/// What the menu, on the main thread, and the world, on the drawing thread, tell
/// each other.
struct MenuLink {
    /// While the menu is open the player does not walk.
    std::atomic<bool> is_open{false};
    /// The player asked to open or close a page of the menu; "" is the first. Called on the
    /// drawing thread. Set it before the world opens, and the next one too.
    std::function<void(std::string_view page)> on_asked = [](std::string_view) {};
    /// The names of all pages.
    std::vector<std::string> pages;
    PageCounts counts;
    std::shared_ptr<VoiceLink> voice = std::make_shared<VoiceLink>();
    std::shared_ptr<GrownRowLink> grown_row = std::make_shared<GrownRowLink>();
    std::shared_ptr<DressingRoom> dressing_room = std::make_shared<DressingRoom>();
};

}  // namespace vw::client
