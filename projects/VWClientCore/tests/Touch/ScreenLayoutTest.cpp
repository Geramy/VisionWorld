#include <VWClientCore/Touch/ScreenLayout.hpp>

#include <VWClientCore/Hud/HudBoard.hpp>
#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <string>

namespace vw::client {
namespace {

constexpr ScreenShape kWide{.width = 956, .height = 440, .safe_left = 62, .safe_right = 62, .safe_bottom = 21};
/// The smallest iPhone.
constexpr ScreenShape kSmall{.width = 375, .height = 667, .safe_top = 20};
constexpr ScreenShape kSmallWide{.width = 667, .height = 375};
constexpr ScreenShape kTall{.width = 440, .height = 956, .safe_top = 62, .safe_bottom = 34};

class ScreenLayoutTest : public testing::TestWithParam<ScreenShape> {
protected:
    ScreenLayoutTest() {
        eye_.fit(GetParam());
        const auto [layout, frame] = ScreenLayout::of(eye_);
        board_.lay_out(layout, frame);
        things_ = ScreenLayout::kThingsInRow - (layout.has_microphone_in_row ? 0 : 1);
    }

    void put(const std::string& name, HudPoint point, float metres) {
        board_.put({.name = name, .point = point, .half_width_metres = metres, .half_height_metres = metres});
    }

    void put_in_row(std::size_t number, float metres) {
        board_.put({.name = std::to_string(number),
                    .half_width_metres = metres,
                    .half_height_metres = metres,
                    .is_in_row = true,
                    .half_row_metres = SideButtons::kRadiusMetres,
                    .importance = 100 - static_cast<int>(number)});
    }
    void put_row() {
        for (std::size_t i = 0; i < things_; ++i) {
            put_in_row(i, SideButtons::kRadiusMetres);
        }
    }

    struct Circle {
        ScreenSpot middle;
        float radius;
    };
    /// As PlayerHud draws it on a flat screen.
    [[nodiscard]] Circle drawn(const std::string& name, float metres) const {
        const auto place = board_.place_of(name);
        EXPECT_TRUE(place) << name;
        const auto unit = eye_.points_per_unit();
        return {{GetParam().width / 2 - std::tan(place->yaw) * unit,
                 GetParam().height / 2 - std::tan(place->pitch) * unit},
                metres / place->metres * unit};
    }
    void expect_inside(const Circle& circle) const {
        const auto& screen = GetParam();
        EXPECT_GE(circle.middle.x - circle.radius, screen.safe_left);
        EXPECT_LE(circle.middle.x + circle.radius, screen.width - screen.safe_right);
        EXPECT_GE(circle.middle.y - circle.radius, screen.safe_top);
        EXPECT_LE(circle.middle.y + circle.radius, screen.height - screen.safe_bottom);
    }

    ScreenEye eye_{1.6F};
    HudBoard board_;
    /// In the row, the map last.
    std::size_t things_ = 0;
};

TEST_P(ScreenLayoutTest, TheButtonsAndTheMapStandInARowAtTheBottom) {
    put_row();
    const auto menu = drawn("0", SideButtons::kRadiusMetres);
    auto last = menu;
    for (std::size_t i = 0; i < things_; ++i) {
        const auto thing = drawn(std::to_string(i), SideButtons::kRadiusMetres);
        EXPECT_GE(thing.radius, 21.99F) << "wide enough for a finger";
        expect_inside(thing);
        EXPECT_NEAR(thing.middle.y, menu.middle.y, 0.1F);
        if (i > 0) {
            EXPECT_GT(thing.middle.x - last.middle.x, 2 * thing.radius + 4);
        }
        last = thing;
    }
    EXPECT_NEAR(menu.middle.x + last.middle.x, GetParam().width, 0.5F) << "in the middle";
}

TEST_P(ScreenLayoutTest, OnlyTheNarrowestPhoneHasTheMicrophoneAbove) {
    EXPECT_EQ(board_.layout().has_microphone_in_row, GetParam().width >= 390);
    put("microphone", HudPoint::TopRight, SideButtons::kRadiusMetres);
    const auto above = drawn("microphone", SideButtons::kRadiusMetres);
    EXPECT_GT(above.radius, 10.0F);
    expect_inside(above);
}

TEST_P(ScreenLayoutTest, TheMapUnfoldsAboveTheButtons) {
    put_row();
    const auto button = drawn("0", SideButtons::kRadiusMetres);
    put_in_row(things_ - 1, MapLook::kRadiusMetres);
    const auto map = drawn(std::to_string(things_ - 1), MapLook::kRadiusMetres);
    EXPECT_LT(map.middle.y + map.radius, button.middle.y - button.radius);
    EXPECT_GE(map.middle.y - map.radius, GetParam().safe_top);
    EXPECT_LE(map.middle.x + map.radius, GetParam().width);
}

TEST_P(ScreenLayoutTest, MessagesStandAboveTheRow) {
    put_row();
    put("trouble", HudPoint::BottomCenter, 0.05F);
    const auto message = drawn("trouble", 0.05F);
    const auto button = drawn("0", SideButtons::kRadiusMetres);
    EXPECT_LT(message.middle.y + message.radius, button.middle.y - button.radius);
}

INSTANTIATE_TEST_SUITE_P(Screens, ScreenLayoutTest, testing::Values(kWide, kTall, kSmall, kSmallWide));

}  // namespace
}  // namespace vw::client
