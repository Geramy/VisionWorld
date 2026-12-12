#include <VWServer/World/NearbyAvatars.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

TEST(NearbyAvatarsTest, ListsTheViewerThenOthersByDistance) {
    SessionTable sessions;
    const auto join = [&](std::uint64_t peer, std::int32_t sector, float x) -> PlayerSession& {
        return sessions.join(PeerId{peer}, "p", {sector, 0, wire::Vec3{x, 0, 0}}, {});
    };
    const auto& viewer = join(1, 0, 1000);
    join(2, 1, 76);     // 100 m away, in the next sector
    join(3, 0, 990);    // 10 m away
    join(4, 0, 100);    // 900 m away

    const auto seen = NearbyAvatars{256.0F}.seen_by(viewer, sessions);
    ASSERT_EQ(seen.size(), 3U);
    EXPECT_EQ(seen[0].player_id(), 1U);
    EXPECT_EQ(seen[1].player_id(), 3U);
    EXPECT_EQ(seen[2].player_id(), 2U);
}

}  // namespace
}  // namespace vw::server
