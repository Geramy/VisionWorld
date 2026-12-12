#pragma once

#include <string>

namespace vw::client {

/// A setting that is part of the build, and that development builds also take from
/// the launch arguments, as in "-ServerAddress 192.168.1.20".
class LaunchSetting {
public:
    [[nodiscard]] static std::string text(const std::string& name, const std::string& built_in);
};

}  // namespace vw::client
