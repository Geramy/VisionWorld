#include <VWClientCore/World/PersonPath.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

using News = PersonPath::News;

/// Somebody walking east at 2 m/s.
PersonPath::Spot walker(double at, std::uint32_t sequence) {
    return {.at = at,
            .place = {static_cast<float>(at * 2.0), 0, 0},
            .velocity = {2, 0, 0},
            .sequence = sequence};
}

TEST(PersonPathTest, LateNewsFillsAGapAndDoubleNewsIsDropped) {
    PersonPath path;
    EXPECT_EQ(path.add(walker(1.0, 1)), News::GoesOn);
    EXPECT_EQ(path.add(walker(1.4, 5)), News::GoesOn);
    EXPECT_DOUBLE_EQ(path.newest_gap(), 0.4);
    EXPECT_EQ(path.add(walker(1.2, 3)), News::GoesOn);
    EXPECT_DOUBLE_EQ(path.newest_gap(), 0.2);
    EXPECT_EQ(path.add(walker(1.2, 3)), News::Nothing);
    EXPECT_NEAR(path.place_at(1.15).x, 2.3F, 0.001F);
}

TEST(PersonPathTest, APlaceWithoutANewMoveIsNoNews) {
    PersonPath path;
    path.add(walker(1.0, 1));
    path.add(walker(1.1, 2));
    auto same = walker(1.1, 2);
    same.at = 1.2;
    EXPECT_EQ(path.add(same), News::Nothing);
    same.sequence = 1;
    EXPECT_EQ(path.add(same), News::Nothing);
    EXPECT_DOUBLE_EQ(path.newest(), 1.1);
}

TEST(PersonPathTest, GuessesForAMomentAndThenStops) {
    PersonPath path;
    path.add(walker(1.0, 1));
    path.add(walker(1.05, 2));
    EXPECT_NEAR(path.place_at(1.15).x, 2.3F, 0.001F);
    const auto end = path.place_at(1.5).x;
    EXPECT_GT(end, 2.3F);
    EXPECT_FLOAT_EQ(path.place_at(9.0).x, end);
    EXPECT_NEAR(path.place_at(0.9).x, 1.8F, 0.001F) << "before the first news they walked as well";
}

TEST(PersonPathTest, AJumpDropsTheWayBefore) {
    PersonPath path;
    path.add(walker(1.0, 1));
    auto away = walker(1.1, 3);
    away.place.z = 30.0F;
    EXPECT_EQ(path.add(away), News::Jumped);
    EXPECT_NEAR(path.place_at(1.1).z, 30.0F, 0.001F);
    EXPECT_EQ(path.add(walker(1.05, 2)), News::Nothing) << "late, and from before the jump";
}

TEST(PersonPathTest, AnAbsurdSpeedTakesNobodyAway) {
    PersonPath path;
    auto spot = walker(1.0, 1);
    spot.velocity = {1e38F, 1e38F, 0};
    path.add(spot);
    EXPECT_FLOAT_EQ(path.place_at(1.3).x, 2.0F);
    EXPECT_FLOAT_EQ(path.place_at(0.7).x, 2.0F);
}

TEST(PersonPathTest, TurnsTheShortWayAndForgetsWhatIsOver) {
    constexpr auto kPi = std::numbers::pi_v<float>;
    PersonPath path;
    for (std::uint32_t i = 0; i < 10; ++i) {
        auto spot = walker(1.0 + 0.1 * i, i);
        spot.yaw = i < 9 ? kPi - 0.1F : 0.1F - kPi;
        path.add(spot);
    }
    EXPECT_NEAR(path.yaw_at(1.85), kPi, 0.001F);
    const auto place = path.place_at(1.8).x;
    path.forget_before(1.8);
    EXPECT_EQ(path.place_at(1.8).x, place);
}

}  // namespace
}  // namespace vw::client
