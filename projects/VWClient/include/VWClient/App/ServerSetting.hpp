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

    /// From VW_SERVER_ADDRESS in CMake, see ServerAddress::parse_list(), or from
    /// VW_DESK and VW_DESK_KEY in a build with Nexus. Launch arguments replace them,
    /// see LaunchSetting: ServerAddress, or Desk, DeskKey, NexusServer, NexusPort,
    /// NexusKey, NexusDomain, NexusRegion and NexusCa. An empty address means no
    /// server.
    [[nodiscard]] static Door door();
};

}  // namespace vw::client
