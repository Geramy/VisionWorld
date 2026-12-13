#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Travel/TravelDesk.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>

#include <algorithm>
#include <vector>

namespace vw::server {

/// Keeps requests to go somewhere far until the land there is worked out, which takes a
/// second or two, and then has them answered. Most get their answer at once. Everybody may
/// have one that waits, so that nobody can keep the land busy for others.
class WaitingTravels {
public:
    /// False when an earlier request of this player still waits. The new one is ignored then.
    [[nodiscard]] bool put(PeerId peer, const packets::VWTravelRequestPacket& request) {
        if (std::ranges::find(waiting_, peer, &Waiting::peer) != waiting_.end()) {
            return false;
        }
        waiting_.push_back({peer, request});
        return true;
    }

    /// Who waits longest comes first. `permits_for(peer, session)` tells what that player may
    /// do. Forgets those who left.
    template <typename Transport, typename PermitsFor>
    void answer_ready(net::ITransport<Transport>& transport, const TravelDesk& desk,
                      SessionTable& sessions, LandStore& land, const PermitsFor& permits_for,
                      TimePoint now) {
        std::erase_if(waiting_, [&](const Waiting& entry) {
            // Someone who waits sends nothing, and is not idle for that.
            auto* session = sessions.hear(entry.peer, now);
            if (session == nullptr) {
                return true;
            }
            const auto permits = permits_for(entry.peer, *session);
            if (!desk.can_answer(*session, entry.request, sessions, land, permits, now)) {
                return false;
            }
            transport.send(entry.peer,
                           desk.answer(*session, entry.request, sessions, land, permits, now));
            return true;
        });
    }

private:
    struct Waiting {
        PeerId peer;
        packets::VWTravelRequestPacket request;
    };

    /// In the order in which they came.
    std::vector<Waiting> waiting_;
};

}  // namespace vw::server
