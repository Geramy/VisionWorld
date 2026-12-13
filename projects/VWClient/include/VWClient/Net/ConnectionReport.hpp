#pragma once

#include <VWClientCore/Net/TroubleWatch.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::client {

enum class ConnectionState : std::uint16_t {
    NoServer,
    BadAddress,
    Connecting,
    Connected,
    /// The first way in got stuck.
    StillConnecting,
    NoNetwork,
    WorldClosed,
    NoAnswer,
    Busy,
    Lost,
    /// Only an update of the app helps.
    AppTooOld,
    ServerTooOld,
    Suspended,
    /// The person went on with another device.
    OtherDevice,
    /// The player wanted it.
    Removed,
};

/// How the visit to a server is going.
struct ConnectionReport {
    /// For someone who was suspended until then. Counts a day that has begun as a whole one.
    [[nodiscard]] static ConnectionReport suspended(const land::Term& term);
    /// Why the server does not let the player in. Empty while it does.
    [[nodiscard]] static std::optional<ConnectionReport> refusal_at(const auto& door) {
        if (const auto& term = door.suspension()) {
            return suspended(*term);
        }
        if (door.is_on_other_device()) {
            return of(ConnectionState::OtherDevice);
        }
        if (door.is_app_too_old()) {
            return of(ConnectionState::AppTooOld);
        }
        return door.is_server_too_old() ? std::optional{of(ConnectionState::ServerTooOld)} : std::nullopt;
    }
    [[nodiscard]] static ConnectionReport of(ConnectionState state) { return {.state = state}; }

    /// One sentence for the player.
    [[nodiscard]] std::string in_words() const;
    [[nodiscard]] LinkHealth health() const;

    ConnectionState state = ConnectionState::NoServer;
    /// For someone suspended, or 0 for good.
    std::uint16_t days_away = 0;
    std::uint32_t others_in_view = 0;
};

}  // namespace vw::client
