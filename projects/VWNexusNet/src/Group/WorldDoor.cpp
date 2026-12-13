#include <VWNexusNet/Group/WorldDoor.hpp>

#include <VWClientCore/Net/NetworkAway.hpp>
#include <VWClientCore/Net/WorldBusy.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/TcpConnection.hpp>

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kGroupTimeout{15};
constexpr std::chrono::seconds kServerTimeout{6};

bool can_reach(const DeskSettings& desk) {
    constexpr std::chrono::milliseconds kTimeout{500};
    try {
        const auto addresses = net::SocketAddress::resolve(desk.host, desk.port);
        return std::ranges::any_of(addresses, [&](const auto& address) {
            return net::TcpConnection::open(address, kTimeout).has_value();
        });
    } catch (const std::runtime_error&) {
        return false;
    }
}

}  // namespace

WorldDoor::WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
                     const NexusSession::Device& device)
    : session_(network, device), desk_(desk) {}

NexusTransport WorldDoor::open(const std::optional<lnsdk::Identity>& person) {
    auto back = go_back();
    auto transport = back ? std::move(*back) : go_in();
    if (person && transport.protocol() == kProtocolVersion) {
        transport.speak_for(*person, session_.device_key());
    }
    return transport;
}

// Straight to the server of the last visit, without asking Nexus for anything.
std::optional<NexusTransport> WorldDoor::go_back() {
    const auto began = std::chrono::steady_clock::now();
    for (int tries = 0; last_ && tries < kMostTriesBack; ++tries) {
        if (tries > 0) {
            std::this_thread::sleep_for(kBetweenTriesBack);
        }
        if (!session_.go_on()) {
            return std::nullopt;
        }
        if (auto transport = try_tunnel()) {
            if (transport->protocol() == kProtocolVersion) {
                return transport;
            }
            last_.reset();
            return std::nullopt;
        }
        if (std::chrono::steady_clock::now() - began >= kLongestWayBack) {
            break;
        }
    }
    if (last_) {
        session_.start_again();
        last_.reset();
    }
    return std::nullopt;
}

std::optional<NexusTransport> WorldDoor::try_tunnel() {
    while (true) {
        const auto began = std::chrono::steady_clock::now();
        try {
            return connect(*last_, kBackTimeout);
        } catch (const std::runtime_error& error) {
            // The app stood still in between, which says nothing about the tunnel.
            if (std::chrono::steady_clock::now() - began >= kBackTimeout + kStoodStill) {
                static_cast<void>(session_.go_on());
                continue;
            }
            // The tunnel stays, for when the network is back.
            expect_network();
            session_.tell(std::string{"Not back at once: "} + error.what());
            return std::nullopt;
        }
    }
}

// A join with Nexus takes up to 20 s to fail, and the network would be back long before.
void WorldDoor::expect_network() {
    if (!can_reach(desk_) && ++tries_without_network_ < kMostTriesWithoutNetwork) {
        throw client::NetworkAway("the network is away");
    }
    tries_without_network_ = 0;
}

NexusTransport WorldDoor::go_in() {
    if (tries_without_network_ > 0) {
        expect_network();
    }
    std::string problem;
    std::optional<NexusTransport> other_version;
    for (const auto& server : in_order(find_servers())) {
        try {
            auto transport = connect(server, kServerTimeout);
            if (transport.protocol() == kProtocolVersion) {
                session_.remember_world(server.key);
                last_ = server;
                has_failed_ = false;
                return transport;
            }
            other_version.emplace(std::move(transport));
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    // It refuses the app, which then knows which of the two is too old.
    if (other_version) {
        return std::move(*other_version);
    }
    // Once it may be the server, which is just being replaced. Twice it may be the tunnel.
    if (std::exchange(has_failed_, !has_failed_)) {
        session_.start_again();
    }
    throw std::runtime_error(problem);
}

// A tunnel that was open before can be a dead one that nothing heals.
std::vector<WorldGroup::Candidate> WorldDoor::find_servers() {
    const auto enter = [this] {
        return WorldGroup::enter(*session_.join(), desk_, kGroupTimeout,
                                 [this](std::string_view step) { session_.tell(step); });
    };
    if (session_.is_open()) {
        try {
            return enter();
        } catch (const std::runtime_error& error) {
            expect_network();
            session_.tell(error.what());
            session_.start_again();
        }
    }
    try {
        return enter();
    } catch (const client::WorldBusy&) {
        throw;
    } catch (const std::runtime_error&) {
        expect_network();
        throw;
    }
}

NexusTransport WorldDoor::connect(const WorldGroup::Candidate& server,
                                  std::chrono::milliseconds timeout) {
    auto transport = NexusTransport::connect(session_.join(), server.address, kWorldPort,
                                             {desk_.owner, session_.device_key()}, timeout,
                                             net::LinkTimes::of_a_player());
    session_.tell("A world server answered");
    return transport;
}

// Nobody gets to the front of the list by the choice of a key, and who was here before
// loses no time.
std::vector<WorldGroup::Candidate> WorldDoor::in_order(
    std::vector<WorldGroup::Candidate> servers) const {
    std::ranges::shuffle(servers, std::random_device{});
    std::ranges::stable_partition(servers, [last = session_.last_world()](const auto& server) {
        return server.key == last;
    });
    return servers;
}

}  // namespace vw::nexus
