#include "TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/MachineView.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Group/WorldRoad.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <algorithm>
#include <fstream>

namespace vw::nexus {
namespace {

using Wish = KeeperRequest::Wish;

/// The keeper, the main world server, and other machines that the owner names in lists.
class MachineKeeperTest : public test::TestWorld {
protected:
    [[nodiscard]] GroupKeeper::Options options() const {
        auto options = options_with(1);
        options.machines = {directory_ / "helpers.txt", directory_ / "spares.txt"};
        return options;
    }

    void name_in(const char* list, std::initializer_list<PublicKey> keys) const {
        std::ofstream file{directory_ / list};
        file << "# machines of the owner\n";
        for (const auto& key : keys) {
            file << key.text() << " under the desk\n";
        }
    }

    Device& join_machine(const std::string& name, Wish place, bool is_server = true) {
        const auto identity = somebody();
        const PublicKey key{identity.public_key()};
        name_in(place == Wish::HelperPlace ? "helpers.txt" : "spares.txt", {key});
        const NexusSession::Device device{
            identity, name, directory_ / (name + ".json"), 0,
            [this, place, key] { return keepers_.answer({place, key.bytes()}); }, is_server};
        auto& machine = devices_.emplace_back(network_.settings(), device);
        static_cast<void>(machine.client());
        return machine;
    }

    MachineView view_of(Device& device) {
        return {device.session.join(), owner_.key(), directory_ / "group.txt"};
    }

    /// Only an admin can make an invite. Nothing is deleted for this: Nexus takes the
    /// rights of a deleted record's key away from the whole group.
    static bool rules(Device& device, const std::string& group) {
        return device.client().create_link_token(600, group, {"read"}).ok;
    }

    MachineGroup::Permissions rights_among_players(const Device& device) {
        for (const auto& entry : MachineGroup::entries_of(owner_.client(), group_)) {
            if (entry.key == device.key()) {
                return entry.permissions;
            }
        }
        return {};
    }

    /// Both can send to each other.
    static bool are_connected(Device& one, Device& other) {
        const auto devices = one.client().fetch_mesh_peers(one.client().node_id());
        return devices.ok && std::ranges::any_of(devices.value, [&](const auto& device) {
                   return PublicKey::parse(device.mgmt_pubkey) == other.key();
               });
    }

    const std::string group_ = *GroupLookup::owned_by(owner_.client(), owner_.key());
    /// Starts when the world server has its place.
    const bool has_world_ = world_.client().is_mesh_active();
    GroupKeeper keepers_{owner_.session.join(), owner_.identity, options()};
};

TEST_F(MachineKeeperTest, AHelperNeedsTier3AndAdmin) {
    auto& helper = join_machine("helper", Wish::HelperPlace);
    auto view = view_of(helper);
    EXPECT_EQ(view.lacks_as_helper(), "It is Tier 3, but no admin of the world servers");
    EXPECT_EQ(keepers_.put_machines_in_order().size(), 3U)
        << "the main server reaches it, and it sees the players' group";
    EXPECT_EQ(rights_among_players(helper), MachineGroup::kLook);
    EXPECT_EQ(view.lacks_as_helper(), "");
    EXPECT_TRUE(keepers_.put_machines_in_order().empty()) << "all is as it should be";
    EXPECT_TRUE(are_connected(helper, world_));
    EXPECT_TRUE(are_connected(world_, helper));

    name_in("helpers.txt", {});
    static_cast<void>(keepers_.put_machines_in_order());
    EXPECT_NE(view.lacks_as_helper(), "");
    EXPECT_TRUE(rights_among_players(helper).empty());
    name_in("helpers.txt", {helper.key()});
    static_cast<void>(keepers_.put_machines_in_order());
    EXPECT_EQ(view.lacks_as_helper(), "") << "it can come back";
}

TEST_F(MachineKeeperTest, AHelperReachesTheMainWorldServerAndNobodyElse) {
    const auto certificate = keepers_.answer({Wish::WorldCertificate, world_.key().bytes()});
    auto world = NexusTransport::listen(
        world_.session.join(), WorldDoor::kWorldPort, 4,
        std::make_shared<WorldBadge>(world_.identity, certificate));
    const std::jthread serves{[&world](const std::stop_token& stop) {
        auto hear = [](PeerId, packets::Channel, ByteView) {};
        while (!stop.stop_requested()) {
            static_cast<void>(world.poll(hear));
            std::this_thread::sleep_for(std::chrono::milliseconds{2});
        }
    }};
    auto& player = join_as("player");
    ASSERT_TRUE(player.client().accept_invite(keepers_.answer({Wish::PlayerCode})).ok);
    auto& helper = join_machine("helper", Wish::HelperPlace);
    static_cast<void>(keepers_.put_machines_in_order());

    WorldRoad road{helper.session.join(), owner_.key(), helper.session.device_key()};
    std::vector<WorldRoad::Trip> trips;
    ASSERT_TRUE(eventually([&] {
        trips = road.go(3);
        return !trips.empty() && !trips.front().answers.empty();
    }));
    ASSERT_EQ(trips.size(), 1U);
    EXPECT_EQ(trips.front().server, world_.key());
    EXPECT_EQ(trips.front().answers.size(), 3U);
}

TEST_F(MachineKeeperTest, NobodyBecomesAHelperAsADevice) {
    auto& device = join_machine("device", Wish::HelperPlace, false);
    const auto said = keepers_.put_machines_in_order();
    EXPECT_TRUE(std::ranges::any_of(said, [](const auto& line) {
        return line.find("join anew as Tier 3") != std::string::npos;
    }));
    EXPECT_EQ(view_of(device).lacks_as_helper(),
              "It is neither Tier 3 nor admin of the world servers");
}

TEST_F(MachineKeeperTest, AHelperHasNoSayOverThePlayers) {
    auto& helper = join_machine("helper", Wish::HelperPlace);
    static_cast<void>(keepers_.put_machines_in_order());
    auto& player = join_as("player");
    ASSERT_TRUE(player.client().accept_invite(keepers_.answer({Wish::PlayerCode})).ok);
    auto& client = helper.client();
    EXPECT_FALSE(client.create_link_token(600, group_, {"read"}).ok);
    EXPECT_FALSE(client.remove_group_member(
        group_, player.identity.pubkey_string()).ok);
    EXPECT_FALSE(client.delete_node(world_.client().node_id()).ok);
    EXPECT_FALSE(rules(helper, group_));
    EXPECT_NE(view_of(helper).lacks_as_spare(), "");
}

TEST_F(MachineKeeperTest, PlayersDoNotTakeMachinesForWorldServers) {
    static_cast<void>(join_machine("helper", Wish::HelperPlace));
    static_cast<void>(join_machine("spare", Wish::SparePlace, false));
    static_cast<void>(keepers_.put_machines_in_order());
    auto& player = join_as("player");
    ASSERT_TRUE(player.client().accept_invite(keepers_.answer({Wish::PlayerCode})).ok);
    const auto devices = player.client().get_group_devices(group_);
    ASSERT_TRUE(devices.ok);
    for (const auto& device : devices.value) {
        EXPECT_TRUE(device.member || PublicKey::parse(device.mgmt_pubkey) == world_.key() ||
                    device.device_name == "keeper");
    }
    EXPECT_EQ(GroupLookup::owned_by(player.client(), owner_.key()), group_);
    EXPECT_EQ(GroupLookup::owned_by(owner_.client(), owner_.key()), group_);
    const auto round = keepers_.put_out();
    EXPECT_TRUE(round.strangers.empty() && round.unknown.empty()) << "the machines stay";
}

TEST_F(MachineKeeperTest, APlayerGetsIntoNoGroupOfMachines) {
    static_cast<void>(join_machine("helper", Wish::HelperPlace));
    auto& player = join_as("player");
    ASSERT_TRUE(player.client().accept_invite(keepers_.answer({Wish::PlayerCode})).ok);
    EXPECT_EQ(keepers_.answer({Wish::HelperPlace, player.key().bytes()}), "");
    EXPECT_EQ(keepers_.answer({Wish::SparePlace, player.key().bytes()}), "");
    for (const auto& group : owner_.client().get_children(group_).value) {
        if (group.type != lnsdk::NodeType::Customer) {
            continue;
        }
        EXPECT_FALSE(player.client().create_link_token(600, group.id, {"read"}).ok);
        EXPECT_FALSE(player.client().move_node(player.client().node_id(), group.id).ok);
        EXPECT_FALSE(rules(player, group.id));
    }
    EXPECT_FALSE(rules(player, group_));
}

TEST_F(MachineKeeperTest, ASpareKeeperIsAnAdminOfBothAndGoesWhenTheListSaysSo) {
    auto& helper = join_machine("helper", Wish::HelperPlace);
    auto& spare = join_machine("spare", Wish::SparePlace, false);
    auto view = view_of(spare);
    EXPECT_NE(view.lacks_as_spare(), "");
    static_cast<void>(keepers_.put_machines_in_order());
    EXPECT_EQ(view.lacks_as_spare(), "");
    EXPECT_TRUE(rules(spare, group_));
    const auto machines = helper.client().get_tree_node(helper.client().node_id()).value.parent_id;
    EXPECT_TRUE(rules(spare, machines));
    EXPECT_TRUE(rules(helper, machines));
    EXPECT_FALSE(rules(helper, group_));

    name_in("spares.txt", {});
    static_cast<void>(keepers_.put_machines_in_order());
    EXPECT_NE(view.lacks_as_spare(), "");
    EXPECT_FALSE(rules(spare, group_));
}

TEST_F(MachineKeeperTest, TheSpareKeeperTakesOver) {
    auto& spare = join_machine("spare", Wish::SparePlace, false);
    static_cast<void>(keepers_.put_machines_in_order());
    auto next = options();
    next.bans = directory_ / "none.txt";
    next.machines = {directory_ / "my-helpers.txt", directory_ / "my-spares.txt"};
    name_in("my-helpers.txt", {});
    name_in("my-spares.txt", {});
    next.founder = owner_.key();
    GroupKeeper keeper{spare.session.join(), spare.identity, next};
    auto& player = join_as("player");
    EXPECT_TRUE(player.client().accept_invite(keeper.answer({Wish::PlayerCode})).ok);
    static_cast<void>(keeper.put_machines_in_order());
    EXPECT_FALSE(rules(owner_, group_)) << "the first one is an admin no more";
    EXPECT_TRUE(rules(spare, group_));
}

TEST_F(MachineKeeperTest, ABanWinsOverTheList) {
    auto& helper = join_machine("helper", Wish::HelperPlace);
    static_cast<void>(keepers_.put_machines_in_order());
    std::ofstream{directory_ / "bans.txt"} << helper.key().fingerprint() << '\n';
    static_cast<void>(keepers_.put_machines_in_order());
    EXPECT_EQ(keepers_.answer({Wish::HelperPlace, helper.key().bytes()}), "");
    EXPECT_FALSE(are_connected(world_, helper));
}

TEST_F(MachineKeeperTest, AMissingListTakesNoRightAway) {
    auto& spare = join_machine("spare", Wish::SparePlace, false);
    static_cast<void>(keepers_.put_machines_in_order());
    std::filesystem::remove(directory_ / "spares.txt");
    EXPECT_EQ(keepers_.put_machines_in_order().size(), 1U) << "and it says so";
    EXPECT_EQ(view_of(spare).lacks_as_spare(), "");
}

TEST_F(MachineKeeperTest, AHelperThatRemovesTheGroupDoesNotHideTheSpares) {
    auto& helper = join_machine("helper", Wish::HelperPlace);
    auto& spare = join_machine("spare", Wish::SparePlace, false);
    static_cast<void>(keepers_.put_machines_in_order());
    auto& client = helper.client();
    ASSERT_TRUE(client.delete_node(client.get_tree_node(client.node_id()).value.parent_id).ok);
    name_in("spares.txt", {});
    GroupKeeper restarted{owner_.session.join(), owner_.identity, options()};
    const auto said = restarted.put_machines_in_order();
    EXPECT_TRUE(std::ranges::any_of(said, [](const auto& line) {
        return line.find("is gone from its place") != std::string::npos;
    }));
    EXPECT_NE(view_of(spare).lacks_as_spare(), "");
}

}  // namespace
}  // namespace vw::nexus
