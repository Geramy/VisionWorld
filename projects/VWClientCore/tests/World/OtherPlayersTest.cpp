#include <VWClientCore/World/OtherPlayers.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

TEST(OtherPlayersTest, ShowsOnlyOthersAndForgetsWhoLeft) {
    OtherPlayers others;
    others.joined(PlayerId{2}, "Grace");
    const std::vector<wire::AvatarState> avatars{{1, 0, {}, {}, 0, 1}, {2, 0, {}, {}, 0, 1}};
    others.now_in_view(avatars, PlayerId{1});
    EXPECT_EQ(others.in_view().size(), 1U);
    EXPECT_TRUE(others.in_view().contains(PlayerId{2}));
    EXPECT_EQ(others.name_of(PlayerId{2}), "Grace");

    others.left(PlayerId{2});
    EXPECT_TRUE(others.in_view().empty());
    EXPECT_EQ(others.name_of(PlayerId{2}), "");
}

}  // namespace
}  // namespace vw::client
