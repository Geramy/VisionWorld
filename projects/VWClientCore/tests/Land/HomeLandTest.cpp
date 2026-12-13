#include "../../../VWNature/tests/Planet/SmallPlanet.hpp"

#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/HomeLand.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

class HomeLandTest : public testing::Test {
protected:
    /// Until there is nothing left to do.
    void make_all() {
        // A step can ask for an area, and the next one for a piece of it.
        for (auto idle = 0; idle < 3; ++idle) {
            while (home_.step()) {
                idle = 0;
            }
            world_.finish();
        }
    }

    nature::LandMaker world_ = nature::SmallPlanet::land();
    const wire::WorldPosition start_ =
        nature::SmallPlanet::place_where(nature::SmallPlanet::land(), [](float metres) { return metres > 100.0F; });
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
    const auto here = LandSpot::at(start_, globe::PieceId::kFinest).piece;
    EXPECT_TRUE(std::ranges::equal(land->chunks.find(here)->heights(),
                                   world_.chunk(here).heights()));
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
    EXPECT_FALSE(land->chunks.find(LandSpot::at(start_, globe::PieceId::kFinest).piece));
    EXPECT_LE(land->chunks.size(), before + 30);
}

}  // namespace
}  // namespace vw::client
