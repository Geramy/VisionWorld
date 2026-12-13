#include "TestWorld.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>

#include <fstream>

namespace vw::nexus {
namespace {

class GroupLookupTest : public test::TestWorld {
protected:
    bool make_group_elsewhere(const std::string& id) {
        auto& client = join_as("stranger").client();
        lnsdk::TreeDelta delta;
        delta.operation = "create_node";
        delta.target_node_id = id;
        delta.node_data.id = id;
        delta.node_data.parent_id =
            *GroupLookup::owned_by(client, devices_.back().key());
        delta.node_data.hostname = "keeper";
        delta.node_data.mgmt_pubkey = owner_.identity.pubkey_string();
        return client.submit_delta(delta).ok;
    }

    const std::string group_ = *GroupLookup::owned_by(owner_.client(), owner_.key());
};

TEST_F(GroupLookupTest, TakesOnlyTheGroupAtTheTop) {
    auto& player = join_as("player");
    ASSERT_TRUE(player.client()
                    .accept_invite(keeper_.answer({KeeperRequest::Wish::PlayerCode}))
                    .ok);
    EXPECT_EQ(GroupLookup::others(owner_.client(), owner_.key()), 0U);
    ASSERT_TRUE(make_group_elsewhere("a-name-that-sorts-first"));
    EXPECT_EQ(GroupLookup::owned_by(owner_.client(), owner_.key()), group_);
    EXPECT_EQ(GroupLookup::owned_by(player.client(), owner_.key()), group_);
    EXPECT_EQ(GroupLookup::others(owner_.client(), owner_.key()), 1U);
    GroupKeeper restarted{owner_.session.join(), owner_.identity, options_with(1)};
    EXPECT_FALSE(restarted.answer({KeeperRequest::Wish::PlayerCode}).empty());
}

TEST_F(GroupLookupTest, StopsWhenTheKnownGroupIsNotThere) {
    const auto file = directory_ / "group.txt";
    const auto start = [&] {
        return GroupKeeper{owner_.session.join(), owner_.identity, options_with(1)};
    };
    EXPECT_NO_THROW(static_cast<void>(start()));
    std::ofstream{file} << "another-group\n";
    EXPECT_THROW(static_cast<void>(start()), std::runtime_error);
    std::ofstream{file} << "";
    EXPECT_THROW(static_cast<void>(start()), std::runtime_error) << "a damaged file";
    std::filesystem::remove(file);
    EXPECT_NO_THROW(static_cast<void>(start())) << "as the first time";
    std::string written;
    std::ifstream{file} >> written;
    EXPECT_EQ(written, group_);
}

}  // namespace
}  // namespace vw::nexus
