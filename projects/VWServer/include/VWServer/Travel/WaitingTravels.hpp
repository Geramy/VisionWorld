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

    /// `gate_for(peer)` tells where the land lets that player in. Forgets those who left.
    template <typename Transport, typename GateFor>
    void answer_ready(net::ITransport<Transport>& transport, const TravelDesk& desk,
                      SessionTable& sessions, LandStore& land, const GateFor& gate_for,
                      TimePoint now) {
        for (auto entry = waiting_.begin(); entry != waiting_.end();) {
            const auto& [peer, request] = *entry;
            auto* session = sessions.find(peer);
            if (session != nullptr) {
                if (!desk.can_answer(*session, request, sessions, land, now)) {
                    ++entry;
                    continue;
                }
                transport.send(peer,
                               desk.answer(*session, request, sessions, land, gate_for(peer), now));
            }
            entry = waiting_.erase(entry);
        }
    }

private:
    std::map<PeerId, packets::VWTravelRequestPacket> waiting_;
};

}  // namespace vw::server
