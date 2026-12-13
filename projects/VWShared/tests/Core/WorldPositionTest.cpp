#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw {
namespace {

using globe::Ball;
using globe::Place;

/// On the equator, in the north, beside both poles and on them.
const std::array kPlaces{position_of(Place::above({1, 0, 0}, 3.0)),
                         position_of(Place::above(globe::Vector{0.3, 0.9, -0.2}.normalized(), 120.0)),
                         position_of(Place::above(globe::Vector{1e-6, 1, 2e-6}.normalized(), 0.0)),
                         position_of(Place::above(globe::Vector{1e-5, -1, 0}.normalized(), 0.0)),
                         position_of(Place::above({0, 1, 0}, 0.0)), position_of(Place::above({0, -1, 0}, 0.0))};

TEST(WorldPositionTest, GoesWhereTheOffsetLeads) {
    for (const auto& here : kPlaces) {
        for (const auto& offset : {wire::Vec3{0.25F, 0, 0}, wire::Vec3{-3, 5, 40}, wire::Vec3{700, -2, -20'000},
                                   wire::Vec3{0, 100, 0}}) {
            const auto there = moved_by(here, offset);
            const auto found = offset_between(here, there);
            // A step is 0.015 mm, and a float at 20 km has steps of 2 mm.
            const auto tolerance = 1e-4F + length(offset) * 2e-7F;
            EXPECT_NEAR(found.x(), offset.x(), tolerance);
            EXPECT_NEAR(found.y(), offset.y(), tolerance);
            EXPECT_NEAR(found.z(), offset.z(), tolerance);
            EXPECT_LT(metres_between(moved_by(here, found), there), 2 * tolerance);
        }
    }
}

TEST(WorldPositionTest, NorthIsTowardsThePole) {
    const auto here = kPlaces[1];
    EXPECT_GT(moved_by(here, {0, 0, -1'000}).y(), here.y());
    EXPECT_LT(moved_by(here, {0, 0, 1'000}).y(), here.y());
}

TEST(WorldPositionTest, MeasuresAlongTheGround) {
    const auto here = kPlaces[0];
    constexpr auto kHalfAround = 3.14159265358979 * Ball::kRadiusMetres;
    const auto quarter = offset_between(here, position_of(Place::above({0, 1, 0}, 0.0)));
    EXPECT_NEAR(quarter.z(), -kHalfAround / 2, 1.0);
    EXPECT_NEAR(quarter.x(), 0.0, 1.0);
    const auto far = moved_by(here, {static_cast<float>(kHalfAround - 5'000), 0, 0});
    EXPECT_NEAR(length(offset_between(here, far)), kHalfAround - 5'000, 1.0);
    EXPECT_NEAR(length(offset_between(here, position_of(Place::above({-1, 0, 0}, 3.0)))), kHalfAround, 1.0);
}

TEST(WorldPositionTest, KnowsHeights) {
    for (const auto& here : kPlaces) {
        const auto up = at_height(here, 250.5F);
        EXPECT_NEAR(height_of(up), 250.5F, 1e-4F);
        EXPECT_NEAR(std::hypot(offset_between(here, up).x(), offset_between(here, up).z()), 0.0F, 1e-4F);
    }
}

TEST(WorldPositionTest, RefusesTheMiddleOfThePlanet) {
    EXPECT_FALSE(is_valid({}));
    EXPECT_TRUE(is_valid(kPlaces[4]));
}

TEST(WorldPositionTest, GivesTheSameNumbersOnEveryComputer) {
    std::int64_t digest = 0;
    auto place = kPlaces[1];
    for (auto i = 0; i < 2'000; ++i) {
        place = moved_by(place, {static_cast<float>(i % 7) * 31.7F, static_cast<float>(i % 3) - 1.0F, 950.25F});
        const auto back = offset_between(place, kPlaces[0]);
        for (const auto number : {place.x(), place.y(), place.z(), static_cast<std::int64_t>(back.x() * 64.0F),
                                  static_cast<std::int64_t>(back.z() * 64.0F)}) {
            digest = static_cast<std::int64_t>(static_cast<std::uint64_t>(digest) * 1'099'511'628'211U) ^ number;
        }
    }
    EXPECT_EQ(digest, -5106513004083469650);
}

}  // namespace
}  // namespace vw
