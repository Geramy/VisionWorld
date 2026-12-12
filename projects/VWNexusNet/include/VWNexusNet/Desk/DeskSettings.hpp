#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <cstdint>
#include <string>

namespace vw::nexus {

/// Where an app gets its first code, and how it recognises the owner of the
/// world. This is all an app has to know.
struct DeskSettings {
    static constexpr std::uint16_t kUsualPort = 8443;

    /// Reads host:port and a key. Throws std::invalid_argument.
    [[nodiscard]] static DeskSettings from(const std::string& address, const std::string& key);

    std::string host;
    std::uint16_t port;
    /// Of the identity that owns the group of the world. It signs the key of the desk.
    PublicKey owner;
};

}  // namespace vw::nexus
