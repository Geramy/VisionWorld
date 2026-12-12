#include "LandFixture.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace vw::land {
namespace {

class LandMapTest : public LandFixture {
protected:
    [[nodiscard]] std::vector<AreaId> under(const wire::WorldPosition& centre, float half) const {
        std::vector<AreaId> ids;
        for (const auto* area : map_.under(*GroundBox::around(centre, half, half)).areas) {
            ids.push_back(area->id);
        }
        std::ranges::sort(ids);
        return ids;
    }

    [[nodiscard]] bool has_unclaimed(const wire::WorldPosition& centre, float half) const {
        return map_.under(*GroundBox::around(centre, half, half)).has_unclaimed;
    }
};

TEST_F(LandMapTest, APositionOnABorderIsInExactlyOneArea) {
    const auto city = claim(kAnn);
    const auto parcel = split(kAnn, city, TileSet::rectangle({2, 2}, 2, 2));
    EXPECT_EQ(at(32.0F, 32.0F), parcel) << "the low edges belong to it";
    EXPECT_EQ(at(31.999F, 32.0F), city);
    EXPECT_EQ(at(63.999F, 63.999F), parcel);
    EXPECT_EQ(at(64.0F, 32.0F), city) << "the high edges do not";
    EXPECT_EQ(at(32.0F, 64.0F), city);
}

TEST_F(LandMapTest, WorksWestAndNorthOfTheOrigin) {
    const auto city = claim(kAnn, {-1, -3});
    const auto parcel = split(kAnn, city, TileSet::rectangle({62, 0}, 2, 2));
    const auto west_of_origin = moved_by({0, 0, wire::Vec3{0, 0, 0}}, wire::Vec3{-1, 0, -3071});
    ASSERT_EQ(west_of_origin.sector_x(), -1);
    EXPECT_EQ(map_.area_at(west_of_origin)->id, parcel);
    EXPECT_EQ(map_.area_at({0, -3, wire::Vec3{0, 0, 1}}), nullptr) << "the origin is another city";
    EXPECT_EQ(at(0, 0, {-1, -3}), city);
    EXPECT_EQ(at(0, 0, {-3, -1}), std::nullopt);

    EXPECT_EQ(under({0, -3, wire::Vec3{0, 0, 16}}, 8), (std::vector{parcel}));
    EXPECT_TRUE(has_unclaimed({0, -3, wire::Vec3{0, 0, 16}}, 8));
}

TEST_F(LandMapTest, KnowsNothingOfImpossiblePositions) {
    claim(kAnn);
    EXPECT_EQ(at(1024.0F, 0), std::nullopt);
    EXPECT_EQ(at(-0.5F, 0), std::nullopt);
    EXPECT_EQ(at(std::nanf(""), 0), std::nullopt);
    EXPECT_FALSE(GroundBox::around({0, 0, wire::Vec3{1024, 0, 0}}, 1, 1));
    EXPECT_FALSE(GroundBox::around({0, 0, wire::Vec3{0, 0, 0}}, -1, 1));
    EXPECT_FALSE(GroundBox::around({0, 0, wire::Vec3{0, 0, 0}}, 1, std::nanf("")));
    EXPECT_FALSE(GroundBox::around({0, 0, wire::Vec3{0, 0, 0}}, 1, 1025));
}

TEST_F(LandMapTest, ABoxCoversEveryAreaItReaches) {
    const auto city = claim(kAnn);
    const auto next = claim(kBob, {1, 0});
    const auto parcel = split(kAnn, city, TileSet::rectangle({2, 2}, 2, 2));
    EXPECT_EQ(under({0, 0, wire::Vec3{48, 0, 48}}, 16), (std::vector{parcel}))
        << "touching the border is not reaching over it";
    EXPECT_EQ(under({0, 0, wire::Vec3{48, 0, 48}}, 16.01F), (std::vector{city, parcel}));
    EXPECT_EQ(under({0, 0, wire::Vec3{64, 0, 48}}, 0), (std::vector{city}));
    EXPECT_EQ(under({0, 0, wire::Vec3{1020, 0, 500}}, 10), (std::vector{city, next}));
    EXPECT_FALSE(has_unclaimed({0, 0, wire::Vec3{1020, 0, 500}}, 10));
    EXPECT_EQ(under({0, 0, wire::Vec3{512, 0, 512}}, 1024), (std::vector{city, next, parcel}));
}

TEST_F(LandMapTest, WorksAtTheEndsOfTheMap) {
    using Sector = std::numeric_limits<std::int32_t>;
    const auto last = claim(kAnn, {Sector::max(), Sector::min()});
    EXPECT_EQ(under({Sector::max(), Sector::min(), wire::Vec3{1023, 0, 0}}, 900),
              (std::vector{last}));
    EXPECT_TRUE(has_unclaimed({Sector::max(), Sector::min(), wire::Vec3{1023, 0, 0}}, 900));
}

}  // namespace
}  // namespace vw::land
