#pragma once

#include <filesystem>

namespace vw::nexus {

/// The authorities that may vouch for a server of the Nexus network.
class RootCertificates {
public:
    /// From now on every connection of this process to the network is checked with those
    /// in `file`. Throws std::runtime_error when there are none in it.
    static void trust(const std::filesystem::path& file);
};

}  // namespace vw::nexus
