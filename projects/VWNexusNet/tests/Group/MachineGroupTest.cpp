#include <VWNexusNet/Group/MachineGroup.hpp>

#include "TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>

namespace vw::nexus {
namespace {

using MachineGroupTest = test::TestWorld;

/// A helper is an admin of its own group and may call it what it likes.
TEST_F(MachineGroupTest, IsNeverAnotherOneOfTheSameName) {
    const auto client = owner_.session.join();
    const auto players = *GroupLookup::owned_by(*client, owner_.key());
    MachineGroup keepers{client, players, MachineGroup::kKeepers, directory_ / "spares.group"};
    ASSERT_TRUE(keepers.invite(owner_.key()));

    lnsdk::TreeDelta delta;
    delta.operation = "create_node";
    delta.node_data.id = delta.target_node_id = "a-name-that-sorts-first";
    delta.node_data.parent_id = players;
    delta.node_data.type = lnsdk::NodeType::Customer;
    delta.node_data.hostname = MachineGroup::kKeepers;
    delta.node_data.mgmt_pubkey = owner_.identity.pubkey_string();
    ASSERT_TRUE(client->submit_delta(delta).ok);

    MachineGroup by_name{client, players, MachineGroup::kKeepers};
    EXPECT_THROW(static_cast<void>(by_name.exists()), std::runtime_error);
    MachineGroup known{client, players, MachineGroup::kKeepers, directory_ / "spares.group"};
    EXPECT_TRUE(known.exists());
}

}  // namespace
}  // namespace vw::nexus
