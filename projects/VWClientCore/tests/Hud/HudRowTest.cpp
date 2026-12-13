#include <VWClientCore/Hud/HudBoard.hpp>

#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
/// Eyes cannot aim at less, in radians at the size that things have in a window.
constexpr auto kSixtyPoints = 60.0F / 1360.0F;

class HudRowTest : public testing::Test {
protected:
    HudRowTest() {
        board_.lay_out(HudLayout::with_menu_bar(), HudFrame{});
        for (std::size_t i = 0; i < SideButtons::kAll.size(); ++i) {
            put(SideButtons::kAll[i].name, i == 0 ? 100 : 80 - static_cast<int>(i));
        }
        put("microphone", 90);
        put_map(MapLook::kRadiusMetres);
    }

    void put(std::string_view name, int importance) {
        board_.put({.name = std::string{name},
                    .half_width_metres = SideButtons::kRadiusMetres,
                    .half_height_metres = SideButtons::kRadiusMetres,
                    .is_in_row = true,
                    .half_row_metres = SideButtons::kHalfSlotMetres,
                    .importance = importance});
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

TEST_F(HudRowTest, TheBarGoesAcrossTheBottomFromTheMenusButton) {
    EXPECT_NEAR(place("menu").yaw, 23.7F * kDegree, 0.1F * kDegree);
    EXPECT_GT(place("microphone").yaw, place("friends").yaw) << "right beside it";
    auto left = place("microphone").yaw;
    for (const auto& button : SideButtons::kAll) {
        if (button.name == "menu") {
            continue;
        }
        const auto at = place(button.name);
        EXPECT_LT(at.yaw, left - kSixtyPoints) << button.name;
        left = at.yaw;
    }
    EXPECT_GT(left, -30 * kDegree);
    EXPECT_LT(left, -20 * kDegree);
}

TEST_F(HudRowTest, TheEyesSeeAStraightLine) {
    const auto height = [&](std::string_view name) {
        const auto at = place(name);
        return std::tan(at.pitch) / std::cos(at.yaw);
    };
    for (const auto& button : SideButtons::kAll) {
        EXPECT_NEAR(height(button.name), std::tan(-30 * kDegree), 0.01F) << button.name;
    }
    EXPECT_LT(place("menu").roll, -8 * kDegree) << "and the discs stand level on it";
    EXPECT_GT(place("more").roll, 8 * kDegree);
}

TEST_F(HudRowTest, NothingMovesWhenPagesAreMissing) {
    const auto microphone = place("microphone").yaw;
    const auto friends = place("friends").yaw;
    for (const auto* name : {"chat", "build", "more", "map"}) {
        board_.take_off(name);
    }
    EXPECT_FLOAT_EQ(place("microphone").yaw, microphone);
    EXPECT_FLOAT_EQ(place("friends").yaw, friends);
}

TEST_F(HudRowTest, TheMapHangsAboveTheBarAtTheRight) {
    const auto map = place("map");
    const auto half = std::atan(MapLook::kRadiusMetres / map.metres);
    const auto button = place("more");
    EXPECT_GT(map.pitch - half, button.pitch + std::atan(SideButtons::kRadiusMetres / button.metres));
    EXPECT_LT(map.pitch + half, -5 * kDegree) << "leaves the way ahead and faces free";
    EXPECT_LT(map.yaw + half, -3 * kDegree) << "and beside whom one talks to";
}

TEST_F(HudRowTest, MessagesHangBelowTheBar) {
    board_.put({.name = "trouble", .point = HudPoint::BottomCenter, .half_width_metres = 0.2F,
                .half_height_metres = 0.03F, .wakes_row = true, .always_shown = true});
    EXPECT_TRUE(board_.wakes_row());
    const auto message = place("trouble");
    EXPECT_LT(message.pitch + std::atan(0.03F / message.metres),
              place("avatar").pitch - std::atan(1.9F * SideButtons::kRadiusMetres / message.metres));
    EXPECT_TRUE(message.follows);
}

TEST_F(HudRowTest, EndsWhereTheEyesDo) {
    const auto eyes = [](float outer, float inner, float down) {
        const auto tangent = [](float degrees) { return std::tan(degrees * kDegree); };
        EyeWindow left{.place = {-0.032F, 0, 0}, .to_left = tangent(outer), .to_right = tangent(inner),
                       .to_top = tangent(45), .to_bottom = tangent(down)};
        auto right = left;
        right.place = {0.032F, 0, 0};
        std::swap(right.to_left, right.to_right);
        return std::array{left, right};
    };
    const auto usual = place("chat").pitch;
    // What a headset wrote into its log, and a simulator.
    for (const auto& [seen, is_lower] : {std::pair{eyes(60, 45, 50), true}, {eyes(45, 45, 29.4F), false}}) {
        board_.lay_out(HudLayout::with_menu_bar(HudFrame::lowest(seen)), HudFrame{});
        EXPECT_EQ(place("chat").pitch == usual, is_lower);
        for (const auto& button : SideButtons::kAll) {
            const auto at = place(button.name);
            const auto bottom = at.pitch - std::atan(SideButtons::kRadiusMetres / at.metres);
            for (const auto& eye : seen) {
                EXPECT_TRUE(eye.sees(at.yaw, bottom, at.metres, 2 * kDegree)) << button.name;
            }
        }
    }
}

TEST_F(HudRowTest, WithoutARowTheyStandAtTheirPoints) {
    board_.lay_out(HudLayout{}, HudFrame{});
    EXPECT_GT(place("menu").yaw, 20 * kDegree) << "a HudItem hangs at the upper left by itself";
    EXPECT_FALSE(place("menu").follows);
}

}  // namespace
}  // namespace vw::client
