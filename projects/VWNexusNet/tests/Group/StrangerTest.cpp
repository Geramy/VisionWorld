#include "RunningServer.hpp"
#include "TestWorld.hpp"

#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/WorldSignature.hpp>

namespace vw::nexus {
namespace {

using Purpose = OwnerCertificate::Purpose;
using Wish = KeeperRequest::Wish;

/// A device in the group that is no world server. No app may stay with it.
class StrangerTest : public test::TestWorld {
protected:
    Device& stranger() {
        auto& device = join_as("stranger", [this] { return keeper_.answer({Wish::PlayerCode}); });
        static_cast<void>(device.client());
        return device;
    }

    /// Asked for once, as the keeper gives only one in a second.
    const std::string& certificate_of_world() {
        if (certificate_.empty()) {
            static_cast<void>(world_.client());
            certificate_ = keeper_.answer({Wish::WorldCertificate, world_.key().bytes()});
        }
        EXPECT_FALSE(certificate_.empty());
        return certificate_;
    }
    NexusTransport open_world() {
        return NexusTransport::listen(
            world_.session.join(), WorldDoor::kWorldPort, 4,
            std::make_shared<WorldBadge>(world_.identity, certificate_of_world()));
    }
    static NexusTransport open_trap(Device& device) {
        return NexusTransport::listen(device.session.join(), WorldDoor::kWorldPort, 4, nullptr);
    }

    TunnelAddress address_of(const Device& device) {
        const auto group = GroupLookup::owned_by(owner_.client(), owner_.key());
        for (const auto& other : owner_.client().get_group_devices(group.value()).value) {
            if (PublicKey::parse(other.mgmt_pubkey) == device.key()) {
                return TunnelAddress::parse(other.tunnel_ip).value();
            }
        }
        throw std::runtime_error("the device is not in the group");
    }

    /// A player in the group who goes straight to `server`.
    NexusTransport visit(Device& player, Device& server, std::chrono::seconds timeout) {
        return NexusTransport::connect(player.session.join(), address_of(server),
                                       WorldDoor::kWorldPort,
                                       {owner_.key(), player.session.device_key()}, timeout);
    }
    Device& player_in_group() {
        auto& player = join_as("player");
        EXPECT_TRUE(player.client().accept_invite(keeper_.answer({Wish::PlayerCode})).ok);
        return player;
    }

    /// The way of the app itself, with a person who must not become known.
    NexusTransport enter_as_an_app(const std::string& name,
                                   const lnsdk::Identity& device = somebody()) {
        WorldDoor door{network_.settings(),
                       {"127.0.0.1", server_.port(), owner_.key()},
                       {device, name, directory_ / (name + ".json"), 0, {}}};
        return door.open(somebody());
    }

    [[nodiscard]] std::string certificate_for(const Device& device, const lnsdk::Identity& by,
                                              Purpose purpose, std::chrono::hours ago = {}) {
        return OwnerCertificate::make(by, device.key(), purpose,
                                      std::chrono::system_clock::now() - ago);
    }

    std::string certificate_;
    DeviceKey asking_{};
    lnsdk::Identity key_ = somebody();
    CodeDesk desk_{[this] { return std::optional{keeper_.answer({Wish::PlayerCode})}; }, {}};
    DeskServer server_{desk_,
                       key_,
                       keeper_.answer({Wish::DeskCertificate, key_.public_key()}),
                       {"127.0.0.1", 0},
                       {}};
};

TEST_F(StrangerTest, WhoIsThereFirstGetsNoPlayerAndKeepsNobodyOut) {
    auto& bad = stranger();
    auto trap = open_trap(bad);
    auto world = open_world();
    const test::RunningServer trapping{trap};
    const test::RunningServer serving{world};
    for (const auto* name : {"one", "two", "three"}) {
        EXPECT_EQ(enter_as_an_app(name).peer_count(), 1U);
        const auto memory = NetworkMemory::read(directory_ / (std::string{name} + ".json"));
        EXPECT_EQ(memory.world, world_.key().text());
    }
    EXPECT_EQ(trapping.others(), 0) << "a stranger heard something from a player";
    EXPECT_EQ(keeper_.put_out().strangers, std::set{bad.key()});
    EXPECT_TRUE(keeper_.put_out().strangers.empty());
}

TEST_F(StrangerTest, AnAppHearsEachStepOfItsWayIn) {
    auto world = open_world();
    const test::RunningServer serving{world};
    std::vector<std::string> steps;
    const NexusSession::Device device{somebody(), "new", directory_ / "new.json", 0, {}, false,
                                      false, [&](auto step) { steps.emplace_back(step); }};
    WorldDoor door{network_.settings(), {"127.0.0.1", server_.port(), owner_.key()}, device};
    static_cast<void>(door.open());
    steps.at(2).resize(std::string_view{"Nexus let this device log in"}.size());
    const std::vector<std::string> all{
        "Looking for the Nexus network", "Logging in to the Nexus network",
        "Nexus let this device log in", "Joined the Nexus network", "The tunnel is open",
        "Asking for the group of the world", "Asking the desk for an invite",
        "The desk gave an invite", "The network took the invite", "Found the servers of the world",
        "Asking a world server", "A world server answered"};
    EXPECT_EQ(steps, all);
}

TEST_F(StrangerTest, AnAppPrefersTheServerOfItsOwnVersion) {
    constexpr auto kNext = kProtocolVersion + 1;
    auto& other = stranger();
    const auto certificate = certificate_for(other, owner_.identity, Purpose::World);
    auto newer = open_trap(other);
    const test::RunningServer next{newer, [&](const auto& question) {
        return WorldSignature::make(other.identity, certificate, question, asking_, kNext);
    }};
    {
        lnsdk::Identity device = somebody();
        asking_ = PublicKey{device.public_key()}.bytes();
        EXPECT_EQ(enter_as_an_app("early", device).protocol(), kNext) << "there is no other";
    }
    auto world = open_world();
    const test::RunningServer serving{world};
    for (const auto* name : {"one", "two"}) {
        lnsdk::Identity device = somebody();
        asking_ = PublicKey{device.public_key()}.bytes();
        EXPECT_EQ(enter_as_an_app(name, device).protocol(), kProtocolVersion);
    }
}

TEST_F(StrangerTest, WhoIsThereSecondGetsNoPlayerAndIsPutOut) {
    auto world = open_world();
    auto& bad = stranger();
    EXPECT_EQ(keeper_.put_out().strangers, std::set{bad.key()});
    const test::RunningServer serving{world};
    EXPECT_EQ(enter_as_an_app("player").peer_count(), 1U);
    EXPECT_TRUE(eventually([&] { return bad.client().get_mesh_peers().empty(); }));
}

TEST_F(StrangerTest, NothingThatAStrangerCanShowIsAProof) {
    auto& bad = stranger();
    auto& player = player_in_group();
    auto trap = open_trap(bad);
    const auto of_owner = [&](Purpose purpose, std::chrono::hours ago) {
        return certificate_for(bad, owner_.identity, purpose, ago);
    };
    const std::pair<const char*, std::string> certificates[] = {
        {"copied", certificate_of_world()},
        {"expired", of_owner(Purpose::World, OwnerCertificate::time_for(Purpose::World))},
        {"of a desk", of_owner(Purpose::Desk, {})},
        {"of another owner", certificate_for(bad, bad.identity, Purpose::World)},
        {"none", ""},
        {"nonsense", "nonsense"}};
    for (const auto& [name, certificate] : certificates) {
        const test::RunningServer trapping{trap, [&](const auto& question) {
            return WorldSignature::make(bad.identity, certificate, question, player.key().bytes());
        }};
        EXPECT_THROW(static_cast<void>(visit(player, bad, kTimeout)), std::runtime_error) << name;
        EXPECT_EQ(trapping.questions(), 1) << name;
        EXPECT_EQ(trapping.others(), 0) << name;
    }
    const test::RunningServer trapping{trap, [&](const auto& question) {
        return WorldSignature::make(bad.identity, of_owner(Purpose::World, {}), question,
                                    player.key().bytes());
    }};
    EXPECT_NO_THROW(static_cast<void>(visit(player, bad, kTimeout))) << "only these were wrong";
}

TEST_F(StrangerTest, WhoPassesTheQuestionOnGetsAnAnswerForThemselves) {
    auto& bad = stranger();
    auto& player = player_in_group();
    auto trap = open_trap(bad);
    const WorldBadge badge{world_.identity, certificate_of_world()};
    {
        const test::RunningServer between{trap, [&](const auto& question) {
            return badge.show(question, bad.key().bytes());
        }};
        EXPECT_THROW(static_cast<void>(visit(player, bad, kTimeout)), std::runtime_error);
        EXPECT_EQ(between.questions(), 1);
    }
    // The real server signs for the device that the tunnel names, whatever it says.
    auto world = open_world();
    const test::RunningServer serving{world};
    EXPECT_THROW(static_cast<void>(NexusTransport::connect(
                     bad.session.join(), address_of(world_), WorldDoor::kWorldPort,
                     {owner_.key(), player.key().bytes()}, kTimeout)),
                 std::runtime_error);
    EXPECT_NO_THROW(static_cast<void>(visit(player, world_, kTimeout)));
}

TEST_F(StrangerTest, WhoIsNotInTheGroupDoesNotReachItsServers) {
    auto world = open_world();
    const test::RunningServer serving{world};
    auto& bad = join_as("outsider");
    const auto own = GroupLookup::owned_by(bad.client(), bad.key()).value();
    lnsdk::TreeDelta delta;
    delta.operation = "create_node";
    delta.target_node_id = delta.node_data.id = "another-group";
    delta.node_data.parent_id = own;
    delta.node_data.mgmt_pubkey = world_.identity.pubkey_string();
    ASSERT_TRUE(bad.client().submit_delta(delta).ok);
    ASSERT_TRUE(bad.client()
                    .set_member_permissions(own, world_.identity.pubkey_string(),
                                            {"read", "connect_private"})
                    .ok);
    const auto lists = [](Device& device, const Device& other) {
        return std::ranges::any_of(device.client().get_mesh_peers(), [&](const auto& peer) {
            return PublicKey::parse(peer.mgmt_pubkey) == other.key();
        });
    };
    ASSERT_TRUE(eventually([&] { return lists(bad, world_); })) << "the network allows it";
    EXPECT_THROW(static_cast<void>(visit(bad, world_, std::chrono::seconds{5})),
                 std::runtime_error);
    EXPECT_FALSE(lists(world_, bad));
    EXPECT_EQ(enter_as_an_app("player").peer_count(), 1U);
}

TEST_F(StrangerTest, WhoAsksTheServerTwiceIsOut) {
    auto& player = player_in_group();
    auto world = open_world();
    const test::RunningServer serving{world};
    auto link = visit(player, world_, kTimeout);
    ASSERT_EQ(link.peer_count(), 1U);
    auto answers = 0;
    link.send(NexusTransport::kServer, packets::VWWorldQuestionPacket{WorldQuestion{}});
    EXPECT_TRUE(eventually([&] {
        link.poll([&](PeerId, packets::Channel, ByteView) { ++answers; });
        return link.peer_count() == 0;
    }));
    EXPECT_EQ(answers, 0);
    EXPECT_EQ(visit(player, world_, kTimeout).peer_count(), 1U) << "but may come again";
}

}  // namespace
}  // namespace vw::nexus
