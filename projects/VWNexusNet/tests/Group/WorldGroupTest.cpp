#include <VWNexusNet/Group/WorldGroup.hpp>

#include "RunningServer.hpp"
#include "TestWorld.hpp"

#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Net/DeviceDirectory.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>
#include <VWShared/Net/TcpListener.hpp>

#include <fstream>
#include <set>
#include <vector>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::uint16_t kWorldPort = 7777;

/// Players who find the world as an app does, with a desk to ask.
class WorldGroupTest : public test::TestWorld {
protected:
    std::vector<WorldGroup::Candidate> enter(Device& player) {
        return WorldGroup::enter(player.client(), desk_at(server_.port()), kTimeout);
    }

    [[nodiscard]] DeskSettings desk_at(std::uint16_t port) const {
        return {"127.0.0.1", port, owner_.key()};
    }

    [[nodiscard]] std::string certificate() {
        return keeper_.answer({KeeperRequest::Wish::DeskCertificate, key_.public_key()});
    }

    NexusTransport open_world() {
        const auto certificate = keeper_.answer(
            {KeeperRequest::Wish::WorldCertificate, world_.key().bytes()});
        return NexusTransport::listen(client_, kWorldPort, 4,
                                      std::make_shared<WorldBadge>(world_.identity, certificate));
    }
    NexusTransport connect(Device& player, const WorldGroup::Candidate& server) {
        return NexusTransport::connect(player.session.join(), server.address, kWorldPort,
                                       {owner_.key(), player.session.device_key()}, kTimeout);
    }

    /// Who `device` can reach, once there are `count` of them.
    static std::set<PublicKey> peers_of(Device& device, std::size_t count) {
        std::set<PublicKey> keys;
        static_cast<void>(eventually([&] {
            keys.clear();
            for (const auto& peer : device.client().get_mesh_peers()) {
                keys.insert(PublicKey::parse(peer.mgmt_pubkey).value());
            }
            return keys.size() == count;
        }));
        return keys;
    }

    lnsdk::Identity key_ = somebody();
    CodeDesk desk_{[this] {
                       auto code = keeper_.answer({KeeperRequest::Wish::PlayerCode});
                       return code.empty() ? std::nullopt : std::optional{std::move(code)};
                   },
                   {}};
    DeskServer server_{desk_, key_, certificate(), {"127.0.0.1", 0}, {}};
    const NexusClient client_ = world_.session.join();
};

TEST_F(WorldGroupTest, ANewPlayerFindsTheWorldAndConnects) {
    auto server = open_world();
    auto& player = join_as("player");
    const auto servers = enter(player);
    ASSERT_EQ(servers.size(), 1U);

    std::optional<test::RunningServer> serving{std::in_place, server};
    const auto transport = connect(player, servers.front());
    serving.reset();
    EXPECT_EQ(transport.peer_count(), 1U);
    const auto arrived = server.take_arrived();
    ASSERT_EQ(arrived.size(), 1U);
    EXPECT_EQ(server.device_of(arrived.front()), player.key().bytes());
}

// As on a phone that showed another app for a while.
TEST_F(WorldGroupTest, APlayerComesBackAfterASleep) {
    auto server = open_world();
    auto& player = join_as("player");
    const auto servers = enter(player);
    ASSERT_EQ(servers.size(), 1U);
    const test::RunningServer serving{server};
    static_cast<void>(connect(player, servers.front()));

    player.session.sleep();
    player.session.wake();
    EXPECT_EQ(connect(player, servers.front()).peer_count(), 1U);
}

TEST_F(WorldGroupTest, TheServerKnowsWhichDeviceAPlayerIsOn) {
    constexpr std::uint16_t kPort = 7778;
    auto& first = join_as("first");
    auto& second = join_as("second");
    const auto& client = client_;
    net::TcpListener listener{net::SocketAddress::from_ipv4(0x7F000001, 0)};
    const NexusDatagrams datagrams{client, kPort};
    DeviceDirectory devices{client};
    ASSERT_TRUE(
        client->expose_service(kPort, "tcp:127.0.0.1:" + std::to_string(listener.port())).ok);

    for (auto* player : {&first, &second}) {
        const auto servers = enter(*player);
        ASSERT_EQ(servers.size(), 1U);
        const auto entrance = player->client().open_egress(servers.front().address.text(), kPort);
        const auto connection = net::TcpConnection::open(
            net::SocketAddress::from_ipv4(0x7F000001, entrance), kTimeout);
        ASSERT_TRUE(connection);
        std::optional<std::pair<net::Socket, net::SocketAddress>> accepted;
        ASSERT_TRUE(eventually([&] { return (accepted = listener.accept_socket()).has_value(); }));
        std::string host;
        ASSERT_TRUE(
            eventually([&] { return !(host = datagrams.host_of(accepted->second)).empty(); }));
        const auto arrived_at = Clock::now();
        std::optional<DeviceKey> device;
        ASSERT_TRUE(eventually([&] {
            return (device = devices.at(*TunnelAddress::parse(host), arrived_at)).has_value();
        }));
        EXPECT_EQ(device, player->key().bytes());
        EXPECT_FALSE(devices.at(*TunnelAddress::parse(host), Clock::now()));
    }
}

TEST_F(WorldGroupTest, APersonIsKnownOnEveryDeviceAndNobodyCanPassForThem) {
    auto server = open_world();
    std::optional<test::RunningServer> serving{std::in_place, server};
    const auto wear = [&](Device& player, const lnsdk::Identity& person) {
        auto transport = connect(player, enter(player).at(0));
        EXPECT_FALSE(transport.own_proof()) << "nobody said who";
        transport.speak_for(person, player.session.device_key());
        return transport;
    };
    const auto person = somebody();
    auto old_headset = wear(join_as("old"), person);
    auto new_headset = wear(join_as("new"), person);
    auto thief = wear(join_as("thief"), somebody());
    serving.reset();
    const auto peers = server.take_arrived();
    ASSERT_EQ(peers.size(), 3U);

    const auto old_proof = old_headset.own_proof().value();
    const auto new_proof = new_headset.own_proof().value();
    EXPECT_EQ(old_proof.person, new_proof.person);
    EXPECT_TRUE(server.vouches_for(peers[0], old_proof));
    EXPECT_TRUE(server.vouches_for(peers[1], new_proof));
    EXPECT_FALSE(server.vouches_for(peers[1], old_proof));

    auto stolen = thief.own_proof().value();
    EXPECT_TRUE(server.vouches_for(peers[2], stolen));
    stolen.person = old_proof.person;
    EXPECT_FALSE(server.vouches_for(peers[2], stolen));
    EXPECT_FALSE(server.vouches_for(peers[2], old_proof));
    EXPECT_FALSE(server.vouches_for(PeerId{99}, old_proof));
}

TEST_F(WorldGroupTest, APlayerWhoWasThereBeforeNeedsNoCode) {
    auto& player = join_as("player");
    const auto servers = enter(player);
    constexpr std::uint16_t kNobody = 1;
    EXPECT_EQ(WorldGroup::enter(player.client(), desk_at(kNobody), kTimeout), servers);
}

TEST_F(WorldGroupTest, PlayersReachTheWorldAndNotEachOther) {
    auto& first = join_as("first");
    auto& second = join_as("second");
    for (auto* player : {&first, &second}) {
        static_cast<void>(enter(*player));
    }
    EXPECT_EQ(peers_of(world_, 3), (std::set{owner_.key(), first.key(), second.key()}));
    for (auto* player : {&first, &second}) {
        EXPECT_EQ(peers_of(*player, 2), (std::set{owner_.key(), world_.key()}));
    }
}

TEST_F(WorldGroupTest, ABannedPlayerIsPutOut) {
    auto& banned = join_as("banned");
    auto& welcome = join_as("welcome");
    const auto owner = owner_.key();
    for (auto* player : {&banned, &welcome}) {
        static_cast<void>(enter(*player));
    }
    const auto before = keeper_.put_out();
    EXPECT_TRUE(before.banned.empty());
    EXPECT_EQ(before.players, 2U);
    std::ofstream{directory_ / "bans.txt"} << banned.key().fingerprint() << '\n';
    EXPECT_EQ(keeper_.put_out().banned, std::set{banned.key()});
    EXPECT_EQ(keeper_.put_out().players, 1U);
    EXPECT_FALSE(GroupLookup::owned_by(banned.client(), owner));
    EXPECT_TRUE(GroupLookup::owned_by(welcome.client(), owner));
    EXPECT_TRUE(eventually([&] { return banned.client().get_mesh_peers().empty(); }));
}

TEST_F(WorldGroupTest, ADeviceRemembersTheNetwork) {
    const auto memory = NetworkMemory::read(directory_ / "world.json");
    EXPECT_EQ(memory.epoch, test::StandInNetwork::kEpochs);
    EXPECT_EQ(memory.chain.size(), 64U);
}

TEST_F(WorldGroupTest, ANewPlayerConnectsAfterTheServersSessionExpires) {
    auto server = open_world();
    network_.expire_token(client_->session_token());
    auto& player = join_as("after-expiry");
    const auto servers = enter(player);
    ASSERT_EQ(servers.size(), 1U);

    std::optional<test::RunningServer> serving{std::in_place, server};
    const auto transport = connect(player, servers.front());
    serving.reset();
    EXPECT_EQ(transport.peer_count(), 1U);
    const auto arrived = server.take_arrived();
    ASSERT_EQ(arrived.size(), 1U);
    EXPECT_EQ(server.device_of(arrived.front()), player.key().bytes());
}

}  // namespace
}  // namespace vw::nexus
