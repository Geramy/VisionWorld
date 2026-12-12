#pragma once

#include <VWClient/Net/AppDoor.hpp>
#include <VWClient/Net/ConnectionReport.hpp>

#include <memory>

namespace vw::client {

/// Where this copy of the app finds its server.
class ServerSetting {
public:
    struct Door {
        /// Null when the player is alone.
        std::shared_ptr<AppDoor> door;
        ConnectionState reason_if_alone = ConnectionState::NoServer;
    };

    /// From VW_SERVER_ADDRESS in CMake; see ServerAddress::parse_list(). The launch
    /// argument "-ServerAddress 192.168.1.20" replaces it in development builds, and
    /// an empty one means no server.
    [[nodiscard]] static Door door();
};

}  // namespace vw::client
