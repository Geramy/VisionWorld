#include <VWNexusNet/Group/WorldGroup.hpp>

#include "StandInNetwork.hpp"

#include <VWNexusNet/Desk/GroupDesk.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <list>
#include <thread>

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

    std::jthread serving{[&](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            server.poll([](auto&&...) {});
            server.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
    }};
    const auto transport =
        NexusTransport::connect(player.session.join(), servers.front(), kWorldPort, kTimeout);
    EXPECT_EQ(transport.peer_count(), 1U);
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
