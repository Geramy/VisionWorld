#pragma once

#include <VWClient/Menu/ControllerWorldCommand.h>
#include <VWClient/Voice/VoiceLink.hpp>
#include <VWClient/Waypoints/WaypointLink.hpp>
#include <VWClientCore/Look/DressingRoom.hpp>
#include <VWClientCore/Menu/PageCounts.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWClientCore/View/HeadPose.hpp>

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
    /// Where the menu covers the world, the player does not walk while it is open.
    std::atomic<bool> is_open{false};
    mutable Mailbox<VWControllerWorldCommand> controller;
    /// The player asked to open or close a page of the menu; "" is the first. Called on the
    /// drawing thread. Set it before the world opens, and the next one too.
    std::function<void(std::string_view page)> on_asked = [](std::string_view) {};
    /// The names of all pages.
    std::vector<std::string> pages;
    PageCounts counts;
    /// Where the player's head is in their room, from the drawing thread.
    std::shared_ptr<LatestValue<HeadPose>> head = std::make_shared<LatestValue<HeadPose>>();
    std::shared_ptr<VoiceLink> voice = std::make_shared<VoiceLink>();
    std::shared_ptr<WaypointLink> waypoints = std::make_shared<WaypointLink>();
    std::shared_ptr<DressingRoom> dressing_room = std::make_shared<DressingRoom>();
    /// By the player since the app began. Only the drawing thread adds to it.
    std::shared_ptr<std::atomic<float>> metres_walked = std::make_shared<std::atomic<float>>(0.0F);
};

}  // namespace vw::client
