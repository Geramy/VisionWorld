#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/Travel/TravelDesk.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>

#include <map>

namespace vw::server {

/// Keeps requests to go somewhere far until the land there is worked out, which takes a
/// second or two, and then has them answered. Most get their answer at once.
class WaitingTravels {
public:
    /// Only the newest request of a player counts.
    void put(PeerId peer, const packets::VWTravelRequestPacket& request) {
        waiting_.insert_or_assign(peer, request);
    }

    /// `permits_for(peer, session)` tells what that player may do. Forgets those who left.
    template <typename Transport, typename PermitsFor>
    void answer_ready(net::ITransport<Transport>& transport, const TravelDesk& desk,
                      SessionTable& sessions, LandStore& land, const PermitsFor& permits_for,
                      TimePoint now) {
        for (auto entry = waiting_.begin(); entry != waiting_.end();) {
            const auto& [peer, request] = *entry;
            auto* session = sessions.find(peer);
            if (session != nullptr) {
                const auto permits = permits_for(peer, *session);
                if (!desk.can_answer(*session, request, sessions, land, permits, now)) {
                    ++entry;
                    continue;
                }
                transport.send(peer,
                               desk.answer(*session, request, sessions, land, permits, now));
            }
            entry = waiting_.erase(entry);
        }
    }

private:
    std::map<PeerId, packets::VWTravelRequestPacket> waiting_;
};

}  // namespace vw::server
