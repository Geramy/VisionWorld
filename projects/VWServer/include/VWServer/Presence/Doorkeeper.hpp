#pragma once

#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWServer/Presence/Farewells.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/PersonKey.hpp>
#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Session/VWOtherDevicePacket.hpp>

#include <chrono>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace vw::server {

/// Decides who may connect, who may enter the world, and who has to go, so that nobody
/// can take the places of others.
class Doorkeeper {
public:
    explicit Doorkeeper(const WorldRules& rules)
        : max_guests_(rules.max_guests),
          max_players_(rules.max_players),
          max_per_device_(rules.connections_per_device),
          hello_timeout_(rules.hello_timeout),
          arrival_limit_(rules) {}

    /// Someone connected from the device at `origin`, which is empty when unknown.
    /// Returns who has to go because of it: nobody, the newcomer or another guest. Does
    /// nothing when they are known already.
    [[nodiscard]] std::vector<PeerId> arrived(PeerId peer, const std::string& origin);

    /// The same for everyone who connected since the last call, and for `speaker`, who may
    /// speak before they are announced.
    template <typename Transport>
    [[nodiscard]] std::vector<PeerId> meet(net::ITransport<Transport>& transport,
                                           std::optional<PeerId> speaker = std::nullopt) {
        auto newcomers = transport.take_arrived();
        if (speaker) {
            newcomers.push_back(*speaker);
        }
        std::vector<PeerId> unwanted;
        for (const auto peer : newcomers) {
            const auto more = arrived(peer, transport.origin_of(peer));
            unwanted.insert(unwanted.end(), more.begin(), more.end());
        }
        return unwanted;
    }

    /// False also for those who are on their way out.
    [[nodiscard]] bool knows(PeerId peer) const { return visitors_.contains(peer); }

    /// Guests may say once who they are, before hello.
    [[nodiscard]] bool awaits_proof(PeerId peer) const;
    void recognise(PeerId guest, const PersonKey& person);
    /// Whether that is true. An honest app sends one good proof at most, so anything else
    /// has to end the visit. That also keeps it at one check for each connection.
    template <typename Transport>
    [[nodiscard]] bool believes(net::ITransport<Transport>& transport, PeerId guest,
                                const auto& proof) {
        const bool is_true = awaits_proof(guest) && transport.vouches_for(guest, proof);
        if (is_true) {
            recognise(guest, proof.person);
        }
        return is_true;
    }
    /// Nothing for someone who did not say.
    [[nodiscard]] std::optional<PersonKey> person_of(PeerId peer) const;

    /// Other visits of the same person, who is in the world with one device at a time. They
    /// may be of another device, or of this one, which lost them before the server noticed.
    [[nodiscard]] std::vector<PeerId> earlier_visits_of(PeerId peer) const;

    /// A guest says hello. False when they cannot enter. Then they have to go.
    [[nodiscard]] bool admits(PeerId guest, TimePoint now);

    /// Safe for those who are unknown here.
    void left(PeerId peer);
    /// The same for someone who went on with another device, and first gets time to hear it.
    template <typename Transport>
    void see_out(net::ITransport<Transport>& transport, PeerId peer, TimePoint now) {
        transport.send(peer, packets::VWOtherDevicePacket{});
        left(peer);
        farewells_.put(peer, now);
    }

    /// Guests who have not said hello in time, and those whose farewell is over. Ask once in
    /// each step of the world: a step that came late counts as kLongestStep, as nobody is to
    /// blame for waiting on a server that had no time.
    [[nodiscard]] std::vector<PeerId> late_guests(TimePoint now);

    static constexpr std::chrono::milliseconds kLongestStep{100};

private:
    struct Visitor {
        std::string origin;
        Duration arrived_at;
        bool is_player = false;
        std::optional<PersonKey> person;
    };

    [[nodiscard]] bool is_limited(const std::string& origin) const {
        return max_per_device_ > 0 && !origin.empty();
    }

    std::size_t max_guests_;
    std::size_t max_players_;
    std::size_t max_per_device_;
    Duration hello_timeout_;
    ArrivalLimit arrival_limit_;
    /// Peer ids grow, so the guest who has waited longest comes first.
    std::map<PeerId, Visitor> visitors_;
    std::map<std::string, std::size_t> connections_by_origin_;
    std::size_t player_count_ = 0;
    Farewells farewells_;
    /// How long the server has had time for guests, and when it last had.
    Duration open_for_{};
    TimePoint last_step_at_{};
};

}  // namespace vw::server
