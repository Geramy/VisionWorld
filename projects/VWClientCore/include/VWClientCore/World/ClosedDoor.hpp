#pragma once

#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Packets/Session/VWSuspendedPacket.hpp>
#include <VWShared/Packets/Session/VWVersionRefusedPacket.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// Why the server does not let the player in. To try again does not help.
class ClosedDoor {
public:
    void operator()(const packets::VWVersionRefusedPacket& packet) {
        server_version_ = packet.server_version();
    }
    void operator()(const packets::VWSuspendedPacket& packet) { suspension_ = packet.term(); }

    /// The server lets only newer apps in.
    [[nodiscard]] bool is_app_too_old() const { return server_version_ > kProtocolVersion; }
    /// The app is newer than the server, which has yet to be updated.
    [[nodiscard]] bool is_server_too_old() const { return server_version_ < kProtocolVersion; }
    /// For how long the player was suspended.
    [[nodiscard]] const std::optional<land::Term>& suspension() const { return suspension_; }

private:
    std::uint32_t server_version_ = kProtocolVersion;
    std::optional<land::Term> suspension_;
};

}  // namespace vw::client
