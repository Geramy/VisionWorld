#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/HomeLand.hpp>
#include <VWNature/Land/UsualWorld.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

class HomeLandTest : public testing::Test {
protected:
    /// Until there is nothing left to do.
    void make_all() {
        do {
            while (home_.step()) {
            }
            world_.finish();  // an area that the last step asked for
        } while (home_.step());
    }

    const wire::WorldPosition start_ = nature::UsualWorld::start();
    nature::LandGenerator world_ = nature::UsualWorld::land();
    HomeLand home_{world_, start_};
};

TEST_F(HomeLandTest, NeverWaitsForAnArea) {
    EXPECT_FALSE(home_.step()) << "the area is only being worked out";
    EXPECT_FALSE(home_.take_land());
}

TEST_F(HomeLandTest, IsTheLandOfTheServer) {
    make_all();
    const auto land = home_.take_land();
    ASSERT_TRUE(land);
    EXPECT_EQ(land->visit, 0U);
    EXPECT_TRUE(land->reaches(start_, 3 * 128.0F));
    const auto here = TerrainChunkId::containing(start_);
    EXPECT_TRUE(std::ranges::equal(land->chunks.find(here)->heights(),
                                   world_.generate(here).heights()));
    EXPECT_FALSE(home_.take_land()) << "nothing new";

    const auto tiles = home_.take_tiles();
    ASSERT_TRUE(tiles);
    EXPECT_EQ(tiles->size(), FarSight::tiles_around(start_).size());
    EXPECT_TRUE(std::ranges::all_of(
        *tiles, [](const auto& entry) { return entry.second->version() == HomeLand::kTileVersion; }));
    EXPECT_FALSE(home_.take_tiles());
}

TEST_F(HomeLandTest, FollowsThePlayer) {
    make_all();
    const auto before = home_.take_land()->chunks.size();
    home_.stand_at(moved_by(start_, {1'000.0F, 0.0F, 0.0F}));
    make_all();
    const auto land = home_.take_land();
    ASSERT_TRUE(land);
    EXPECT_TRUE(land->reaches(moved_by(start_, {1'000.0F, 0.0F, 0.0F}), 3 * 128.0F));
    EXPECT_FALSE(land->chunks.find(TerrainChunkId::containing(start_)));
    EXPECT_LE(land->chunks.size(), before + 30);
}

}  // namespace
}  // namespace vw::client
