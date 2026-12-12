#include <VWServer/Interest/InterestGrid.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

class InterestGridTest : public testing::Test {
protected:
    void join(std::uint64_t player, std::int32_t sector, float x, float z = 0.0F) {
        sessions_.join(PeerId{player}, "p", {sector, 0, wire::Vec3{x, 0, z}}, {});
    }

    std::vector<std::uint64_t> around(const InterestCell& centre, std::size_t enough = 1'000) {
        InterestGrid grid{64.0F};
        grid.rebuild(sessions_);
        std::vector<std::uint64_t> players;
        for (const auto* session : grid.around(centre, enough)) {
            players.push_back(session->avatar().player_id());
        }
        return players;
    }

    SessionTable sessions_;
};

TEST_F(InterestGridTest, CellsContinueAcrossSectors) {
    EXPECT_EQ(InterestCell::containing({0, 0, wire::Vec3{1023.9F, 5, 0}}), (InterestCell{0, 31}));
    EXPECT_EQ(InterestCell::containing({1, -1, wire::Vec3{0, 5, 1023.9F}}), (InterestCell{-1, 32}));
}

TEST_F(InterestGridTest, FindsTheNearestCellsFirstAndNobodyFarAway) {
    join(1, 1, 33.0F);           // two cells east, in the next sector
    join(2, 0, 1020.0F);         // in the cell itself
    join(3, 1, 10.0F, 40.0F);    // one cell east and one south
    join(4, 1, 100.0F);          // four cells east
    join(5, 0, 1020.0F, 100.0F); // three cells south
    EXPECT_EQ(around({0, 31}), (std::vector<std::uint64_t>{2, 3, 1}));
    EXPECT_EQ(around({0, 31}, 2), (std::vector<std::uint64_t>{2, 3}));
    EXPECT_TRUE(around({500, 31}).empty());
}

TEST_F(InterestGridTest, GroupsHoldEveryoneOnce) {
    for (std::uint64_t player = 1; player <= 50; ++player) {
        join(player, 0, static_cast<float>(player % 5) * 100.0F);
    }
    InterestGrid grid{64.0F};
    grid.rebuild(sessions_);
    EXPECT_EQ(grid.groups().size(), 5U);
    for (const auto& group : grid.groups()) {
        EXPECT_EQ(group.members.size(), 10U);
    }
}

}  // namespace
}  // namespace vw::server
