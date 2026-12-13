#include <VWClientCore/Hud/HudBoard.hpp>

#include <VWClientCore/Map/MapLook.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr HudOwner kLamp{42};

class HudBoardTest : public testing::Test {
protected:
    static HudItem item(const char* name, HudPoint point, HudOwner owner = {}, int importance = 0) {
        return {.name = name, .owner = owner, .point = point, .half_width_metres = 0.1F,
                .half_height_metres = 0.05F, .importance = importance};
    }

    [[nodiscard]] float pitch_of(const char* name, HudOwner owner = {}) const {
        return board_.place_of(name, owner)->pitch;
    }

    HudBoard board_;
};

TEST_F(HudBoardTest, PutsThingsWhereTheirPointIs) {
    board_.put(item("map", HudPoint::TopRight));
    const auto place = *board_.place_of("map");
    EXPECT_FLOAT_EQ(place.metres, HudSpots::at(HudPoint::TopRight).metres);
    EXPECT_LT(place.yaw, -15 * kDegree) << "to the right";
    EXPECT_GT(place.pitch, kDegree);
}

TEST_F(HudBoardTest, ThingsAtOnePointLineUpTheMostImportantFirst) {
    board_.put(item("second", HudPoint::BottomCenter, {}, 1));
    board_.put(item("first", HudPoint::BottomCenter, {}, 2));
    board_.put(item("third", HudPoint::BottomCenter));
    EXPECT_GT(pitch_of("first"), pitch_of("second") + 2 * std::atan(0.05F / 1.5F));
    EXPECT_GT(pitch_of("second"), pitch_of("third") + 2 * std::atan(0.05F / 1.5F));

    board_.take_off("first");
    EXPECT_FALSE(board_.place_of("first"));
    EXPECT_NEAR(pitch_of("second"), HudSpots::at(HudPoint::BottomCenter).begin - std::atan(0.05F / 1.5F),
                0.001F);
}

TEST_F(HudBoardTest, TheSystemAlwaysWins) {
    auto greedy = item("leave", HudPoint::Left, kLamp, 1'000);
    greedy.half_height_metres = 0.24F;
    board_.put(greedy);
    ASSERT_TRUE(board_.place_of("leave", kLamp));
    EXPECT_FALSE(board_.place_of("leave")) << "not the system's";

    board_.put(item("leave", HudPoint::Left));
    EXPECT_TRUE(board_.place_of("leave"));
    EXPECT_FALSE(board_.place_of("leave", kLamp)) << "no room left";
    board_.take_off("leave", kLamp);
    EXPECT_TRUE(board_.place_of("leave"));
}

TEST_F(HudBoardTest, WhatIsTooLargeIsNotShown) {
    auto wide = item("banner", HudPoint::TopCenter, kLamp);
    wide.half_width_metres = 1.0F;
    board_.put(wide);
    EXPECT_FALSE(board_.place_of("banner", kLamp));
    wide.half_width_metres = 0.1F;
    board_.put(wide);
    EXPECT_TRUE(board_.place_of("banner", kLamp)) << "the same thing, but smaller";
}

TEST_F(HudBoardTest, HidesEverythingButWhatTheSystemAlwaysShows) {
    auto warning = item("warning", HudPoint::BottomCenter);
    warning.always_shown = true;
    auto pretender = item("warning", HudPoint::Left, kLamp);
    pretender.always_shown = true;
    board_.put(warning);
    board_.put(pretender);
    board_.put(item("map", HudPoint::TopRight));
    board_.show(false);
    EXPECT_TRUE(board_.place_of("warning"));
    EXPECT_FALSE(board_.place_of("warning", kLamp));
    EXPECT_FALSE(board_.place_of("map"));
    board_.show(true);
    EXPECT_TRUE(board_.place_of("map"));
}

TEST_F(HudBoardTest, AWarningIsNeverLeftOut) {
    auto large = item("menu", HudPoint::BottomCenter, {}, 1'000);
    large.half_height_metres = 0.19F;
    board_.put(large);
    auto warning = item("warning", HudPoint::BottomCenter);
    warning.always_shown = true;
    warning.half_height_metres = 0.3F;
    board_.put(warning);
    EXPECT_TRUE(board_.place_of("warning"));
    EXPECT_FALSE(board_.place_of("menu"));
}

TEST_F(HudBoardTest, AThingCanMoveToAnotherPoint) {
    board_.put(item("map", HudPoint::TopRight));
    board_.put(item("map", HudPoint::TopLeft));
    EXPECT_GT(board_.place_of("map")->yaw, 0.0F);
}

TEST_F(HudBoardTest, NewLooksDoNotChangeTheOrder) {
    board_.put(item("clock", HudPoint::BottomLeft));
    board_.put(item("other", HudPoint::BottomLeft));
    const auto before = pitch_of("clock");
    board_.put(item("clock", HudPoint::BottomLeft));
    EXPECT_EQ(pitch_of("clock"), before);
}

TEST_F(HudBoardTest, TheMapFitsInEveryCornerTogetherWithAClock) {
    constexpr auto kMap = MapLook::kRadiusMetres + MapLook::kMarkMetres;
    for (const auto point : {HudPoint::TopLeft, HudPoint::TopRight, HudPoint::BottomLeft,
                             HudPoint::BottomRight}) {
        board_.put({.name = "map",
                    .point = point,
                    .half_width_metres = kMap,
                    .half_height_metres = kMap,
                    .importance = 1});
        board_.put(item("clock", point));
        ASSERT_TRUE(board_.place_of("map")) << HudPoints::name_of(point);
        ASSERT_TRUE(board_.place_of("clock")) << HudPoints::name_of(point);
        EXPECT_LT(std::abs(pitch_of("map")), std::abs(pitch_of("clock"))) << "nearer to the middle";
    }
}

TEST_F(HudBoardTest, TheFirstThingOfEveryPointIsEasyToSee) {
    for (std::size_t index = 0; index < HudPoints::kCount; ++index) {
        const auto point = static_cast<HudPoint>(index);
        board_.put(item("thing", point));
        const auto place = *board_.place_of("thing");
        EXPECT_LT(std::hypot(place.yaw, place.pitch), 34 * kDegree) << HudPoints::name_of(point);
        board_.take_off("thing");
    }
}

TEST(HudSpotsTest, NoTwoOverlapAndTheMiddleStaysFree) {
    constexpr auto kFree = 3.0F * kDegree;
    const auto& spots = HudSpots::kAll;
    // Closer to the middle they cannot be wished.
    const auto yaw_of = [](const HudSpot& spot) {
        const auto side = HudFrame::kNearestSide - spot.half_width;
        return spot.side == HudSpot::Side::Middle ? 0.0F : spot.side == HudSpot::Side::Left ? side : -side;
    };
    for (std::size_t i = 0; i < spots.size(); ++i) {
        const auto& a = spots[i];
        EXPECT_TRUE(std::abs(yaw_of(a)) - a.half_width > kFree ||
                    std::min(std::abs(a.begin), std::abs(a.end)) > kFree) << i;
        for (std::size_t j = 0; j < i; ++j) {
            const auto& b = spots[j];
            const auto beside = std::abs(yaw_of(a) - yaw_of(b)) >= a.half_width + b.half_width;
            const auto above = std::min(a.begin, a.end) >= std::max(b.begin, b.end);
            const auto below = std::max(a.begin, a.end) <= std::min(b.begin, b.end);
            EXPECT_TRUE(beside || above || below) << i << " and " << j;
        }
    }
}

}  // namespace
}  // namespace vw::client
