#include <VWClientCore/Hud/HudBoard.hpp>
#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/Map/MapLook.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

/// Two eyes 6.4 cm apart that see less towards the nose.
std::array<EyeWindow, 2> eyes(float outer, float inner, float up, float down) {
    const auto tangent = [](float degrees) { return std::tan(degrees * kDegree); };
    EyeWindow left{.place = {-0.032F, 0, 0}, .to_left = tangent(outer), .to_right = tangent(inner),
                   .to_top = tangent(up), .to_bottom = tangent(down)};
    auto right = left;
    right.place = {0.032F, 0, 0};
    std::swap(right.to_left, right.to_right);
    return {left, right};
}

TEST(HudFrameTest, AnEyeSeesWhatIsInItsWindow) {
    const auto [left, right] = eyes(50, 40, 40, 40);
    const auto sees = [&](const EyeWindow& eye, float yaw) { return eye.sees(yaw * kDegree, 0, 1.75F, 0); };
    EXPECT_TRUE(sees(left, 48));
    EXPECT_FALSE(sees(right, 48));
    EXPECT_TRUE(sees(right, -48));
    EXPECT_FALSE(sees(left, -48));
    EXPECT_FALSE(sees(left, 180));
    EXPECT_FALSE(left.sees(0, 41 * kDegree, 1.75F, 0));
    EXPECT_FALSE(left.sees(0, 39 * kDegree, 1.75F, 3 * kDegree));
}

TEST(HudFrameTest, AWideViewGivesWhatThePlayerWishes) {
    const auto wide = eyes(55, 45, 45, 45);
    for (const auto side : {22.0F, 27.0F, 33.0F, 39.0F}) {
        const auto frame = HudFrame::within(wide, side * kDegree);
        EXPECT_FLOAT_EQ(frame.side, side * kDegree);
        EXPECT_FLOAT_EQ(frame.top, HudFrame{}.top);
        EXPECT_FLOAT_EQ(frame.bottom, HudFrame{}.bottom);
    }
    EXPECT_FLOAT_EQ(HudFrame::within(wide, 0).side, HudFrame::kNearestSide);
    EXPECT_FLOAT_EQ(HudFrame::within(wide, 9).side, HudFrame::kFarthestSide);
}

TEST(HudFrameTest, BothEyesSeeEverythingWhole) {
    const auto narrow = eyes(48, 34, 26, 27);
    const auto frame = HudFrame::within(narrow, 39 * kDegree);
    EXPECT_LT(frame.side, 33 * kDegree);
    EXPECT_GT(frame.side, 27 * kDegree);
    for (const auto& eye : narrow) {
        for (const auto side : {-frame.side, frame.side}) {
            EXPECT_TRUE(eye.sees(side, frame.top, 1.75F, 2.9F * kDegree));
            EXPECT_TRUE(eye.sees(side, frame.bottom, 1.75F, 2.9F * kDegree));
        }
    }
}

TEST(HudFrameTest, ThingsAtTheSidesEndInLineWhateverTheirSize) {
    HudBoard board;
    const auto put = [&](const char* name, HudPoint point, float half) {
        board.put({.name = name, .point = point, .half_width_metres = half, .half_height_metres = half});
    };
    const auto outer_edge = [&](const char* name, float half) {
        const auto place = *board.place_of(name);
        return std::abs(place.yaw) + std::atan(half / place.metres);
    };
    put("map", HudPoint::TopRight, MapLook::kRadiusMetres);
    put("button", HudPoint::Left, MapLook::kButtonMetres);
    for (const auto side : {HudFrame::kNearestSide, HudFrame::kUsualSide, HudFrame::kFarthestSide}) {
        board.fit({.side = side});
        EXPECT_NEAR(outer_edge("map", MapLook::kRadiusMetres), side, 1e-5F);
        EXPECT_NEAR(outer_edge("button", MapLook::kButtonMetres), side, 1e-5F);
    }
    board.fit({});
    put("map", HudPoint::TopRight, MapLook::kButtonMetres);
    EXPECT_NEAR(outer_edge("map", MapLook::kButtonMetres), HudFrame::kUsualSide, 1e-5F) << "folded";
}

TEST(HudFrameTest, TheMapLeavesTheMiddleFree) {
    constexpr auto kHalf = MapLook::kRadiusMetres + MapLook::kMarkMetres;
    HudBoard board;
    board.put({.name = "map", .point = HudPoint::TopRight, .half_width_metres = kHalf,
               .half_height_metres = kHalf});
    const auto place = *board.place_of("map");
    EXPECT_GT(std::abs(place.yaw) - std::atan(kHalf / place.metres), 20 * kDegree);
}

TEST(HudFrameTest, ALowViewHasRoomForLess) {
    HudBoard board;
    const auto put = [&](const char* name, int importance) {
        board.put({.name = name, .point = HudPoint::TopLeft, .half_width_metres = 0.15F,
                   .half_height_metres = 0.15F, .importance = importance});
    };
    put("first", 2);
    board.fit({.top = 16 * kDegree});
    EXPECT_TRUE(board.place_of("first"));
    put("second", 1);
    EXPECT_FALSE(board.place_of("second"));
    board.fit({.top = 2 * kDegree});
    EXPECT_FALSE(board.place_of("first"));
}

}  // namespace
}  // namespace vw::client
