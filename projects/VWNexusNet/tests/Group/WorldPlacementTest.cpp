#include "TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>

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
        return device.client().get_group_devices(group_).value;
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
    EXPECT_EQ(keeper_.answer({Wish::WorldPlace}), "") << "one after the other";
    GroupKeeper restarted{owner_.session.join(), owner_.identity, {directory_ / "bans.txt", 1}};
    EXPECT_EQ(restarted.answer({Wish::WorldPlace}), "") << "one is there";
    GroupKeeper larger{owner_.session.join(), owner_.identity, {directory_ / "bans.txt", 2}};
    EXPECT_NE(larger.answer({Wish::WorldPlace}), "");
}

TEST_F(WorldPlacementTest, AServerThatIsNoMoreGivesItsPlaceBack) {
    std::ofstream{directory_ / "bans.txt"} << world_.key().fingerprint() << " its disk died\n";
    EXPECT_EQ(keeper_.apply_bans(), std::set{world_.key()});
    EXPECT_TRUE(keeper_.apply_bans().empty());
    GroupKeeper restarted{owner_.session.join(), owner_.identity, {directory_ / "bans.txt", 1}};
    auto& next = join_as("next", [&] { return restarted.answer({Wish::WorldPlace}); });
    EXPECT_TRUE(next.client().is_mesh_active());
    EXPECT_TRUE(std::ranges::any_of(seen_by(owner_), [&](const auto& device) {
        return PublicKey::parse(device.mgmt_pubkey) == next.key() && !device.member;
    }));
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
