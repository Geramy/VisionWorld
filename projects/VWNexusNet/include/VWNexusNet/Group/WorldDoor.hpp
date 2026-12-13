#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Group/WorldGroup.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace vw::nexus {

/// A player's whole way from nothing but an app to a world server. Nobody types a
/// code or an address.
class WorldDoor {
public:
    using Transport = NexusTransport;

    static constexpr std::uint16_t kWorldPort = 7777;

    WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
              const NexusSession::Device& device);

    /// Takes seconds the first time. Throws std::runtime_error with the reason; try
    /// again later, see client::ReturnPause. May be called for several visits at once, but from
    /// one thread. Without a `person` the player is a guest. A server of another version
    /// is taken only when there is none of the version of this app. Who was in before
    /// gets back to the same server at once, also after a long sleep.
    [[nodiscard]] NexusTransport open(const std::optional<lnsdk::Identity>& person = {});

    /// Closes all sockets, as before the system stops the app. The next open() makes new ones.
    /// For any thread.
    void sleep() { session_.sleep(); }

private:
    /// A server that takes longer to answer somebody who comes back is looked for anew.
    static constexpr std::chrono::milliseconds kBackTimeout{1'500};
    /// When nothing came back by then, the greeting of the two tunnels got lost, and only a new
    /// one helps. Three ways there and back have to fit in, so a far server gets longer.
    static constexpr std::chrono::milliseconds kShortestPatience{250};
    static constexpr std::chrono::milliseconds kLongestPatience{1'000};
    static constexpr std::chrono::milliseconds kSparePatience{100};
    /// A server that misses somebody for so long may have given up what the tunnel agreed on.
    /// Then a question that overtakes the new greeting is lost.
    static constexpr std::chrono::seconds kShortAbsence{5};
    static constexpr std::chrono::microseconds kShortestGreeting{20'000};
    static constexpr std::chrono::microseconds kLongestGreeting{300'000};
    /// Over its time by this much, a try was stopped together with the app.
    static constexpr std::chrono::seconds kStoodStill{2};
    /// Some networks let nobody reach the desk. Then the app joins anew all the same.
    static constexpr int kMostTriesWithoutNetwork = 10;

    /// What a tunnel sends first after a long sleep can be lost while the network is not back.
    /// The server counts how often a device arrives, so only so many tries.
    static constexpr int kMostTriesBack = 4;
    static constexpr std::chrono::milliseconds kLongestWayBack{3'000};
    static constexpr std::chrono::milliseconds kBetweenTriesBack{200};

    [[nodiscard]] std::optional<NexusTransport> go_back();
    /// Null when the server does not answer in time, or the app stood still meanwhile. Throws
    /// client::NetworkAway.
    [[nodiscard]] std::optional<NexusTransport> try_tunnel();
    [[nodiscard]] bool was_long_away() const;
    void let_greeting_arrive() const;
    /// Whether the app did, since it began to try the tunnel.
    [[nodiscard]] static bool stood_still(std::chrono::steady_clock::time_point tried_at);
    /// Throws client::NetworkAway when nothing answers, not even the desk.
    void expect_network();
    [[nodiscard]] NexusTransport go_in();
    [[nodiscard]] std::vector<WorldGroup::Candidate> find_servers();
    [[nodiscard]] NexusTransport connect(const WorldGroup::Candidate& server,
                                         std::chrono::milliseconds timeout,
                                         const Asking& asking = {});
    /// How somebody asks who comes back: each question on new sockets.
    [[nodiscard]] Asking asking_back();
    [[nodiscard]] std::vector<WorldGroup::Candidate> in_order(
        std::vector<WorldGroup::Candidate> servers) const;

    NexusSession session_;
    DeskSettings desk_;
    /// Where the last visit was.
    std::optional<WorldGroup::Candidate> last_;
    /// How long that server took to prove itself.
    std::chrono::microseconds last_answer_{};
    std::shared_ptr<const NexusTransport::Moment> last_flush_;
    bool has_failed_ = false;
    /// In a row.
    int tries_without_network_ = 0;
};

}  // namespace vw::nexus
