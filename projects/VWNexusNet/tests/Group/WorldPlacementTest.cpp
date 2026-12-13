#include "TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Identity/OwnerCertificate.hpp>

#include <algorithm>
#include <fstream>

namespace vw::nexus {
namespace {

/// The world server has an identity that owns nothing, in a group of the keeper.
class WorldPlacementTest : public test::TestWorld {
protected:
    using Wish = KeeperRequest::Wish;

    WorldPlacementTest() { static_cast<void>(world_.client()); }

    /// The devices in the group that `device` sees, by key.
    std::vector<lnsdk::NetworkDevice> seen_by(Device& device) {
        const auto devices = device.client().get_group_devices(group_);
        EXPECT_TRUE(devices.ok) << devices.error;
        return devices.value;
    }

    std::string group_ = *GroupLookup::owned_by(owner_.client(), owner_.key());
};

TEST_F(WorldPlacementTest, PlayersReachTheServerAndNotEachOther) {
    for (const auto* name : {"first", "second"}) {
        auto& player = join_as(name);
        ASSERT_TRUE(player.client().accept_invite(keeper_.answer({Wish::PlayerCode})).ok);
        auto is_there = false;
        for (const auto& device : seen_by(player)) {
            const auto is_world = PublicKey::parse(device.mgmt_pubkey) == world_.key();
            is_there = is_there || is_world;
            EXPECT_EQ(device.member, device.device_name != "keeper" && !is_world);
            EXPECT_EQ(device.can_connect, !device.member);
        }
        EXPECT_TRUE(is_there);
    }
}

TEST_F(WorldPlacementTest, TheServerCanLetNobodyInAndPutNobodyOut) {
    auto& player = join_as("player");
    ASSERT_TRUE(player.client().accept_invite(keeper_.answer({Wish::PlayerCode})).ok);
    auto& server = world_.client();
    EXPECT_FALSE(GroupLookup::owned_by(server, world_.key()));
    EXPECT_FALSE(server.create_link_token(60, group_, {"read"}).ok);
    for (const auto& device : seen_by(world_)) {
        EXPECT_FALSE(server.remove_group_member(group_, device.mgmt_pubkey).ok);
        EXPECT_FALSE(server.delete_node(device.node_id).ok && !device.is_self);
    }
    EXPECT_TRUE(GroupLookup::owned_by(player.client(), owner_.key()));
}

TEST_F(WorldPlacementTest, TheKeeperPlacesNoMoreServersThanAllowed) {
    const auto next = PublicKey{somebody().public_key()}.bytes();
    EXPECT_EQ(keeper_.answer({Wish::WorldPlace, next}), "") << "one after the other";
    GroupKeeper restarted{owner_.session.join(), owner_.identity, options_with(1)};
    EXPECT_EQ(restarted.answer({Wish::WorldPlace, next}), "") << "one is there";
    EXPECT_NE(restarted.answer({Wish::WorldPlace, world_.key().bytes()}), "");
    GroupKeeper larger{owner_.session.join(), owner_.identity, options_with(2)};
    EXPECT_NE(larger.answer({Wish::WorldPlace, next}), "");
}

TEST_F(WorldPlacementTest, AServerThatIsNoMoreGivesItsPlaceBack) {
    std::ofstream{directory_ / "bans.txt"} << world_.key().fingerprint() << " its disk died\n";
    EXPECT_EQ(keeper_.put_out().banned, std::set{world_.key()});
    EXPECT_TRUE(keeper_.put_out().banned.empty());
    EXPECT_EQ(keeper_.answer({Wish::WorldPlace, world_.key().bytes()}), "");
    GroupKeeper restarted{owner_.session.join(), owner_.identity, options_with(1)};
    auto& next = join_as("next", [&] {
        return restarted.answer({Wish::WorldPlace, devices_.back().key().bytes()});
    });
    EXPECT_TRUE(next.client().is_mesh_active());
    EXPECT_TRUE(std::ranges::any_of(seen_by(owner_), [&](const auto& device) {
        return PublicKey::parse(device.mgmt_pubkey) == next.key() && !device.member;
    }));
}

TEST_F(WorldPlacementTest, OnlyAServerInItsPlaceGetsACertificate) {
    const auto is_signed = [this](const PublicKey& key) {
        GroupKeeper keeper{owner_.session.join(), owner_.identity, options_with(2)};
        const auto certificate = keeper.answer({Wish::WorldCertificate, key.bytes()});
        return OwnerCertificate::holder_of(certificate, owner_.key(),
                                           OwnerCertificate::Purpose::World,
                                           std::chrono::system_clock::now()) == key;
    };
    EXPECT_TRUE(is_signed(world_.key()));
    auto& stranger =
        join_as("stranger", [this] { return keeper_.answer({Wish::PlayerCode}); });
    static_cast<void>(stranger.client());
    EXPECT_FALSE(is_signed(stranger.key())) << "nobody named it";
    EXPECT_FALSE(is_signed(PublicKey{somebody().public_key()})) << "it is not in the group";

    std::filesystem::remove(directory_ / "worlds.txt");
    EXPECT_TRUE(is_signed(world_.key())) << "the register was lost";
    std::ofstream{directory_ / "bans.txt"} << world_.key().fingerprint();
    EXPECT_FALSE(is_signed(world_.key()));
}

TEST_F(WorldPlacementTest, ADeviceThatNobodyNamedIsNoWorldServer) {
    std::filesystem::remove(directory_ / "worlds.txt");
    GroupKeeper restarted{owner_.session.join(), owner_.identity, options_with(1)};
    const auto round = restarted.put_out();
    EXPECT_EQ(round.unknown, std::set{world_.key()});
    EXPECT_TRUE(round.strangers.empty());
    EXPECT_EQ(seen_by(owner_).size(), 2U);

    const auto other = PublicKey{somebody().public_key()}.bytes();
    EXPECT_NE(restarted.answer({Wish::WorldPlace, other}), "") << "there is room";
    const auto next = restarted.put_out();
    EXPECT_EQ(next.strangers, std::set{world_.key()}) << "the only world server is another one";
    EXPECT_TRUE(next.unknown.empty());
    EXPECT_EQ(seen_by(owner_).size(), 1U);
}

TEST_F(WorldPlacementTest, ARoundThatSeesNobodyIsNoGoodRound) {
    owner_.client().set_session_token("");
    EXPECT_THROW(static_cast<void>(keeper_.put_out()), std::runtime_error);
}

TEST_F(WorldPlacementTest, AServerStaysInItsPlaceWithoutTheKeeper) {
    const NexusSession::Device same{world_.identity, "world", directory_ / "world.json", 0,
                                    []() -> std::string { throw std::runtime_error("gone"); }};
    NexusSession later{network_.settings(), same};
    EXPECT_TRUE(later.join()->is_mesh_active());
}

TEST_F(WorldPlacementTest, ANewServerDoesNotJoinWithoutAPlace) {
    auto& late = join_as("late", [] { return std::string{}; });
    EXPECT_THROW(static_cast<void>(late.client()), std::runtime_error);
    auto& wrong = join_as("wrong", [] { return std::string{"12345678"}; });
    EXPECT_THROW(static_cast<void>(wrong.client()), std::runtime_error);
    EXPECT_EQ(seen_by(owner_).size(), 2U);
}

TEST_F(WorldPlacementTest, TheDeskCannotTakeMoreCodesThanItsShare) {
    auto codes = 0;
    while (codes < 100 && !keeper_.answer({Wish::PlayerCode}).empty()) {
        ++codes;
    }
    EXPECT_EQ(codes, 60);
}

}  // namespace
}  // namespace vw::nexus
