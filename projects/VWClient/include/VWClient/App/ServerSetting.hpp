#pragma once

#include <string>

namespace vw::client {

/// Where this copy of the app finds its server.
class ServerSetting {
public:
    /// For ServerAddress::parse_list(). Set with VW_SERVER_ADDRESS in CMake. The
    /// launch argument "-ServerAddress 192.168.1.20" replaces it in development
    /// builds, and an empty one means no server.
    [[nodiscard]] static std::string addresses();
};

}  // namespace vw::client
