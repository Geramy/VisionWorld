#pragma once

#include <VWClient/Sign/SignPicture.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWClientCore/Waypoints/WaypointWords.hpp>

#include <functional>
#include <memory>

namespace vw::client {

struct WaypointPicture {
    WaypointWords words;
    std::shared_ptr<const SignPicture> picture;
};

/// Has the signs of waypoints painted on the main thread, for the drawing thread.
struct WaypointLink {
    /// Asks for a picture. Called on the drawing thread. Set it before the world opens.
    std::function<void(const WaypointWords&)> on_sign = [](const WaypointWords&) {};
    Mailbox<WaypointPicture> pictures;
};

}  // namespace vw::client
