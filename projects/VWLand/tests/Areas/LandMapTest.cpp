#include "LandFixture.hpp"

#include <cmath>
#include <limits>

namespace vw::land {
namespace {

using LandMapTest = LandFixture;

TEST_F(LandMapTest, APositionOnABorderIsInExactlyOneArea) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({2, 2}, 2, 2));
    EXPECT_EQ(at(32.001F, 32.001F), parcel);
    EXPECT_EQ(at(31.999F, 32.001F), city);
    EXPECT_EQ(at(63.999F, 63.999F), parcel);
    EXPECT_EQ(at(64.001F, 32.001F), city);
    EXPECT_EQ(at(32.001F, 64.001F), city);
    for (auto x = 31.9995F; x < 32.0005F; x += 0.0001F) {
        const auto owner = at(x, 40.0F);
        EXPECT_TRUE(owner == city || owner == parcel);
    }
}

TEST_F(LandMapTest, TheOwnerOfTheGroundHasTheAirAndTheDepthsToo) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({62, 0}, 2, 2));
    const things::CityFrame frame{kCities.at(0, 0)};
    for (const auto height : {-800.0F, 0.0F, 3'000.0F, 400'000.0F}) {
        // Near a corner, where up is not the up of the middle of the city.
        EXPECT_EQ(map_.area_at(frame.on_ground(1'023.5F, 0.5F, height))->id, parcel) << height;
        EXPECT_EQ(map_.area_at(frame.on_ground(1'024.5F, 0.5F, height)), nullptr) << height;
    }
}

TEST_F(LandMapTest, KnowsNothingOfImpossiblePositions) {
    claim(kAnn);
    EXPECT_EQ(at(1'024.5F, 5), std::nullopt);
    EXPECT_EQ(at(-0.5F, 5), std::nullopt);
    EXPECT_EQ(map_.area_at({}), nullptr) << "the middle of the planet";
    constexpr auto kFar = std::numeric_limits<std::int64_t>::max();
    EXPECT_EQ(map_.area_at({kFar, kFar, kFar}), nullptr);
}

}  // namespace
}  // namespace vw::land
