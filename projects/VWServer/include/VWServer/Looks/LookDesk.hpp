#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWLand/Storage/LandChanges.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::server {

/// Lets everyone in the world look as they have chosen, and tells them so themselves.
/// `PresenceNews` tells the others.
class LookDesk {
public:
    /// Someone with an account enters.
    template <typename Transport>
    void arrived(net::ITransport<Transport>& transport, PlayerSession& session,
                        const land::LandBooks& books) {
        session.set_look(look_of(session.person(), books), ++looks_);
        transport.send(session.peer(), packets::VWPlayerLookPacket{session.player(), session.look()});
    }

    /// Something was stored. Empty when nobody knows what changed.
    template <typename Transport>
    void note(net::ITransport<Transport>& transport,
                     const std::optional<land::LandChanges>& changes, const land::LandBooks& books,
                     SessionTable& sessions) {
        for (const auto peer : concerned(changes, books, sessions)) {
            arrived(transport, *sessions.find(peer), books);
        }
    }

private:
    [[nodiscard]] static PlayerSession::Look look_of(PersonId person, const land::LandBooks& books);
    /// Those who now look different.
    [[nodiscard]] static std::vector<PeerId> concerned(
        const std::optional<land::LandChanges>& changes, const land::LandBooks& books,
        const SessionTable& sessions);

    std::uint64_t looks_ = 0;
};

}  // namespace vw::server
