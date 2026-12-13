#include <VWClientCore/Hud/HudBoard.hpp>

#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
/// Eyes cannot aim at less, in radians at the size that things have in a window.
constexpr auto kSixtyPoints = 60.0F / 1360.0F;

class HudRowTest : public testing::Test {
protected:
    HudRowTest() {
        board_.lay_out(HudLayout::with_row(HudFrame::kUsualSide), HudFrame{});
        for (std::size_t i = 0; i < SideButtons::kAll.size(); ++i) {
            board_.put({.name = std::string{SideButtons::kAll[i].name},
                        .half_width_metres = SideButtons::kRadiusMetres,
                        .half_height_metres = SideButtons::kRadiusMetres,
                        .is_in_row = true,
                        .importance = 100 - static_cast<int>(i)});
        }
        put_map(MapLook::kButtonMetres);
    }

    void put_map(float half) {
        board_.put({.name = "map",
                    .half_width_metres = half,
                    .half_height_metres = half,
                    .is_in_row = true,
                    .half_row_metres = MapLook::kButtonMetres,
                    .importance = 1});
    }

    [[nodiscard]] HudPlace place(std::string_view name) const {
        const auto found = board_.place_of(name);
        EXPECT_TRUE(found) << name;
        return found.value_or(HudPlace{});
    }

    HudBoard board_;
};

TEST_F(HudRowTest, AllButtonsAndThenTheMapStandBesideEachOther) {
    auto left = std::numeric_limits<float>::infinity();
    for (const auto& button : SideButtons::kAll) {
        const auto at = place(button.name);
        EXPECT_LT(at.yaw, left - kSixtyPoints) << button.name;
        left = at.yaw;
    }
    const auto map = place("map");
    EXPECT_LT(map.yaw, left - kSixtyPoints);
    EXPECT_NEAR(map.yaw, -place("menu").yaw, 1e-4F) << "in the middle of the view";
    EXPECT_LT(std::abs(map.yaw), 14 * kDegree) << "not in a corner";
}

TEST_F(HudRowTest, TheEndsAreALittleHigher) {
    const auto higher = place("menu").pitch - place("chat").pitch;
    EXPECT_GT(higher, 0.5F * kDegree);
    EXPECT_LT(higher, 3 * kDegree);
}

TEST_F(HudRowTest, TheMapUnfoldsUpwardsAndMovesNoButton) {
    const auto before = place("build");
    const auto folded = place("map");
    put_map(MapLook::kRadiusMetres);
    const auto map = place("map");
    EXPECT_FLOAT_EQ(map.yaw, folded.yaw);
    EXPECT_FLOAT_EQ(place("build").yaw, before.yaw);
    const auto top_of_button = before.pitch + std::atan(SideButtons::kRadiusMetres / before.metres);
    EXPECT_GT(map.pitch - std::atan(MapLook::kRadiusMetres / map.metres), top_of_button);
    const auto half = std::atan(MapLook::kRadiusMetres / map.metres);
    EXPECT_LT(map.pitch + half, -8 * kDegree) << "leaves the way ahead free";
    const auto lift = HudLayout::with_row(HudFrame::kUsualSide).row->lift;
    EXPECT_LT(map.pitch + half + lift, -3 * kDegree) << "below faces, also while it is awake";
    EXPECT_GT(std::abs(map.yaw) - half, 3 * kDegree) << "and beside whom one talks to";
}

TEST_F(HudRowTest, UnfoldingIsOneSmoothMove) {
    auto last = place("map").pitch;
    for (auto radius = MapLook::kButtonMetres; radius < MapLook::kRadiusMetres; radius += 0.002F) {
        put_map(radius);
        const auto pitch = place("map").pitch;
        EXPECT_GE(pitch, last);
        EXPECT_LT(pitch - last, 0.5F * kDegree);
        last = pitch;
    }
}

TEST_F(HudRowTest, MessagesHangBelowTheRow) {
    board_.put({.name = "trouble", .point = HudPoint::BottomCenter, .half_width_metres = 0.2F,
                .half_height_metres = 0.03F, .wakes_row = true, .always_shown = true});
    EXPECT_TRUE(board_.wakes_row());
    const auto message = place("trouble");
    EXPECT_LT(message.pitch + std::atan(0.03F / message.metres),
              place("chat").pitch - std::atan(SideButtons::kRadiusMetres / message.metres));
    EXPECT_TRUE(message.follows);
}

TEST_F(HudRowTest, NearerToTheMiddleIsHigher) {
    const auto usual = place("chat").pitch;
    board_.lay_out(HudLayout::with_row(27 * kDegree), HudFrame{.side = 27 * kDegree});
    EXPECT_GT(place("chat").pitch, usual + 3 * kDegree);
    board_.lay_out(HudLayout::with_row(39 * kDegree), HudFrame{.side = 39 * kDegree});
    EXPECT_LT(place("chat").pitch, usual - 3 * kDegree);
}

TEST_F(HudRowTest, WithoutARowTheyStandAtTheirPoints) {
    board_.lay_out(HudLayout{}, HudFrame{});
    EXPECT_GT(place("menu").yaw, 20 * kDegree) << "a HudItem hangs at the upper left by itself";
    EXPECT_FALSE(place("menu").follows);
}

}  // namespace
}  // namespace vw::client
