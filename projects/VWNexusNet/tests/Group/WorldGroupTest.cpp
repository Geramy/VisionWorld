#include <VWNexusNet/Group/WorldGroup.hpp>

#include "StandInNetwork.hpp"

#include <VWNexusNet/Desk/GroupDesk.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Net/DeviceDirectory.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>
#include <VWShared/Net/TcpListener.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <list>
#include <thread>
#include <vector>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::uint16_t kWorldPort = 7777;

/// A world server and players, each with a real SDK client.
class WorldGroupTest : public ::testing::Test {
protected:
    static constexpr std::chrono::seconds kTimeout{20};

    WorldGroupTest() { std::filesystem::create_directories(directory_); }
    ~WorldGroupTest() override { std::filesystem::remove_all(directory_); }

    struct Player {
        [[nodiscard]] PublicKey key() const { return PublicKey{identity.public_key()}; }
        [[nodiscard]] lnsdk::LemonadeNexusClient& client() { return *session.join(); }

        lnsdk::Identity identity;
        NexusSession session;
    };

    Player& join_as(const std::string& name) {
        const auto identity = somebody();
        const NexusSession::Device device{identity, name, directory_ / (name + ".json")};
        return players_.emplace_back(Player{identity, {network_.settings(), device}});
    }

    std::vector<TunnelAddress> enter(Player& player) {
        return WorldGroup::enter(player.client(), desk_at(desk_.port()), kTimeout);
    }

    [[nodiscard]] DeskSettings desk_at(std::uint16_t port) const {
        return {"127.0.0.1", port, PublicKey{owner_.public_key()}};
    }

    template <typename Condition>
    static bool eventually(Condition&& condition) {
        const auto deadline = Clock::now() + kTimeout;
        while (!condition()) {
            if (Clock::now() > deadline) {
                return false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        return true;
    }

    static lnsdk::Identity somebody() {
        lnsdk::Identity identity;
        identity.generate();
        return identity;
    }

    std::filesystem::path directory_ =
        std::filesystem::path{::testing::TempDir()} /
        ::testing::UnitTest::GetInstance()->current_test_info()->name();
    test::StandInNetwork network_{(std::filesystem::create_directories(directory_), directory_)};
    std::list<Player> players_;
    lnsdk::Identity owner_ = somebody();
    NexusSession world_{network_.settings(), {owner_, "world", directory_ / "world.json"}};
    GroupDesk desk_{world_.join(), owner_, {"127.0.0.1", 0, directory_ / "bans.txt", {}}};
};

TEST_F(WorldGroupTest, ANewPlayerFindsTheWorldAndConnects) {
    auto server = NexusTransport::listen(world_.join(), kWorldPort, 4);
    auto& player = join_as("player");
    const auto servers = enter(player);
    ASSERT_EQ(servers.size(), 1U);

    std::vector<std::optional<DeviceKey>> arrived;
    std::jthread serving{[&](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            server.poll([](auto&&...) {});
            for (const auto peer : server.take_arrived()) {
                arrived.push_back(server.device_of(peer));
            }
            server.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
    }};
    const auto transport =
        NexusTransport::connect(player.session.join(), servers.front(), kWorldPort, kTimeout);
    EXPECT_EQ(transport.peer_count(), 1U);
    serving.request_stop();
    serving.join();
    EXPECT_EQ(arrived, std::vector{std::optional{player.key().bytes()}});
}

TEST_F(WorldGroupTest, TheServerKnowsWhichDeviceAPlayerIsOn) {
    constexpr std::uint16_t kPort = 7778;
    auto& first = join_as("first");
    auto& second = join_as("second");
    const auto& client = world_.join();
    net::TcpListener listener{net::SocketAddress::from_ipv4(0x7F000001, 0)};
    const NexusDatagrams datagrams{client, kPort};
    DeviceDirectory devices{client};
    ASSERT_TRUE(
        client->expose_service(kPort, "tcp:127.0.0.1:" + std::to_string(listener.port())).ok);

    for (auto* player : {&first, &second}) {
        const auto servers = enter(*player);
        ASSERT_EQ(servers.size(), 1U);
        const auto entrance = player->client().open_egress(servers.front().text(), kPort);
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
    auto server = NexusTransport::listen(world_.join(), kWorldPort, 4);
    const auto connect = [&](Player& player, const lnsdk::Identity& person) {
        const auto servers = enter(player);
        std::jthread serving{[&](const std::stop_token& stop) {
            while (!stop.stop_requested()) {
                server.poll([](auto&&...) {});
                server.flush();
                std::this_thread::sleep_for(std::chrono::milliseconds{5});
            }
        }};
        auto transport = NexusTransport::connect(player.session.join(), servers.at(0), kWorldPort,
                                                 kTimeout);
        EXPECT_FALSE(transport.own_proof()) << "nobody said who";
        transport.speak_for(person, player.session.device_key());
        return transport;
    };
    const auto person = somebody();
    auto old_headset = connect(join_as("old"), person);
    auto new_headset = connect(join_as("new"), person);
    auto thief = connect(join_as("thief"), somebody());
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
    EXPECT_TRUE(eventually([&] { return world_.join()->get_mesh_peers().size() == 2; }));
    for (auto* player : {&first, &second}) {
        EXPECT_TRUE(eventually([&] { return !player->client().get_mesh_peers().empty(); }));
        const auto peers = player->client().get_mesh_peers();
        ASSERT_EQ(peers.size(), 1U);
        EXPECT_EQ(PublicKey::parse(peers.front().mgmt_pubkey), PublicKey{owner_.public_key()});
    }
}

TEST_F(WorldGroupTest, ABannedPlayerIsPutOut) {
    auto& banned = join_as("banned");
    auto& welcome = join_as("welcome");
    const PublicKey owner{owner_.public_key()};
    for (auto* player : {&banned, &welcome}) {
        static_cast<void>(enter(*player));
    }
    EXPECT_TRUE(desk_.apply_bans().empty());
    std::ofstream{directory_ / "bans.txt"} << banned.key().fingerprint() << '\n';
    EXPECT_EQ(desk_.apply_bans(), std::vector{banned.key()});
    EXPECT_FALSE(GroupLookup::owned_by(banned.client(), owner));
    EXPECT_TRUE(GroupLookup::owned_by(welcome.client(), owner));
    EXPECT_TRUE(eventually([&] { return banned.client().get_mesh_peers().empty(); }));
}

TEST_F(WorldGroupTest, ADeviceRemembersTheNetwork) {
    const auto memory = NetworkMemory::read(directory_ / "world.json");
    EXPECT_EQ(memory.epoch, 1U);
    EXPECT_EQ(memory.chain.size(), 64U);
}

}  // namespace
}  // namespace vw::nexus
