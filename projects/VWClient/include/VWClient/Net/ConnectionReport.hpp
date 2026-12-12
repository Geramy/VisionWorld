#pragma once

#include <VWClientCore/Net/TroubleWatch.hpp>

#include <cstdint>
#include <string>

namespace vw::client {

enum class ConnectionState : std::uint32_t {
    NoServer,
    BadAddress,
    Connecting,
    Connected,
    NoAnswer,
    Busy,
    Lost,
    /// Only an update of the app helps.
    AppTooOld,
    ServerTooOld,
};

/// How the visit to a server is going.
struct ConnectionReport {
    /// One sentence for the player.
    [[nodiscard]] std::string in_words() const;
    [[nodiscard]] LinkHealth health() const;

    ConnectionState state = ConnectionState::NoServer;
    std::uint32_t others_in_view = 0;
};

}  // namespace vw::client
