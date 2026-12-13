#pragma once

#import <Network/Network.h>

#include <functional>
#include <string>

namespace vw::client {

/// Hears from the system when the device reaches the internet in another way: through
/// another Wi-Fi, over the mobile network, or with a VPN switched on or off.
class PathWatch {
public:
    /// `on_another` comes on a thread of the system, and never for the first way.
    explicit PathWatch(std::function<void()> on_another);
    ~PathWatch();
    PathWatch(const PathWatch&) = delete;
    PathWatch& operator=(const PathWatch&) = delete;

private:
    void look_at(nw_path_t path);

    std::function<void()> on_another_;
    nw_path_monitor_t monitor_;
    /// Only the queue of the monitor uses it.
    std::string way_;
};

}  // namespace vw::client
