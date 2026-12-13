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
constexpr ScreenShape kTall{.width = 440, .height = 956, .safe_top = 62, .safe_bottom = 34};

class ScreenLayoutTest : public testing::TestWithParam<ScreenShape> {
protected:
    ScreenLayoutTest() {
        eye_.fit(GetParam());
        const auto [layout, frame] = ScreenLayout::of(eye_);
        board_.lay_out(layout, frame);
    }

    void put(const std::string& name, HudPoint point, float metres) {
        board_.put({.name = name, .point = point, .half_width_metres = metres, .half_height_metres = metres});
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
};

TEST_P(ScreenLayoutTest, TheButtonsFitAFingerAndStayInside) {
    for (int i = 0; i < 5; ++i) {
        put(std::to_string(i), HudPoint::Left, SideButtons::kRadiusMetres);
    }
    for (int i = 0; i < 5; ++i) {
        const auto button = drawn(std::to_string(i), SideButtons::kRadiusMetres);
        EXPECT_GE(button.radius, 21.99F);
        expect_inside(button);
        if (i > 0) {
            const auto above = drawn(std::to_string(i - 1), SideButtons::kRadiusMetres);
            EXPECT_NEAR(button.middle.y - above.middle.y, 2 * button.radius + ScreenLayout::kGapPoints, 0.1F);
        }
    }
}

TEST_P(ScreenLayoutTest, TheMapIsInTheCornerAndAwayFromTheButtons) {
    put("map", HudPoint::TopRight, MapLook::kRadiusMetres);
    put("button", HudPoint::Left, SideButtons::kRadiusMetres);
    const auto map = drawn("map", MapLook::kRadiusMetres);
    const auto button = drawn("button", SideButtons::kRadiusMetres);
    expect_inside(map);
    EXPECT_GT(std::hypot(map.middle.x - button.middle.x, map.middle.y - button.middle.y),
              map.radius + button.radius);
}

INSTANTIATE_TEST_SUITE_P(Screens, ScreenLayoutTest, testing::Values(kWide, kTall));

}  // namespace
}  // namespace vw::client
