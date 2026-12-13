#include <VWClientCore/Hud/ButtonGroup.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

namespace vw::client {
namespace {

constexpr float kFrame = 0.01F;

class ButtonGroupTest : public testing::Test {
protected:
    /// A round thing a metre away, `up` metres above the middle.
    static RoundTarget place(float up) {
        return {wire::Vec3{0, up, -1}, wire::Vec3{0.04F, 0, 0}, wire::Vec3{0, 0.04F, 0}};
    }

    /// Looks that high, pinches for a moment and lets go.
    std::optional<std::size_t> pinch(float up) {
        const Ray ray{wire::Vec3{0, 0, 0}, wire::Vec3{0, up, -1}};
        EXPECT_FALSE(frame({.walking = Pinch{.number = ++count_, .ray = ray}, .other = {}}));
        return frame({});
    }
    std::optional<std::size_t> frame(const HeldPinches& held) {
        pinches_.update(held);
        return buttons_.update(pinches_, places_, map_, kFrame);
    }

    std::array<ButtonGroup::Place, 3> places_{place(0.1F), place(0.0F), place(-0.1F)};
    ButtonGroup::Place map_;
    ButtonGroup buttons_{3};
    PinchClaims pinches_;
    std::uint32_t count_ = 0;
};

TEST_F(ButtonGroupTest, TellsWhichOneWasPinched) {
    EXPECT_EQ(pinch(0.1F), 0U);
    EXPECT_EQ(pinch(0.0F), 1U);
    EXPECT_EQ(pinch(-0.1F), 2U);
    EXPECT_FALSE(pinch(0.5F));
}

TEST_F(ButtonGroupTest, BetweenTwoTheNearerOneIsMeant) {
    EXPECT_EQ(pinch(0.052F), 0U);
    EXPECT_EQ(pinch(0.048F), 1U);
    map_ = place(-0.18F);
    EXPECT_EQ(pinch(-0.13F), 2U);
    EXPECT_FALSE(pinch(-0.15F)) << "that is the map's";
}

TEST_F(ButtonGroupTest, TellsWhosePinchDidNothing) {
    const Ray ray{wire::Vec3{0, 0, 0}, wire::Vec3{0, -0.1F, -1}};
    EXPECT_FALSE(frame({.walking = Pinch{.number = 1, .ray = ray}, .other = {}}));
    EXPECT_FALSE(buttons_.missed());
    EXPECT_FALSE(frame({.walking = Pinch{.number = 1, .x = 0.2F, .ray = ray}, .other = {}}));
    ASSERT_TRUE(buttons_.missed());
    EXPECT_EQ(buttons_.missed()->number, 2U);
    EXPECT_EQ(buttons_.missed()->why, RoundButton::Ignored::HandMoved);
}

TEST_F(ButtonGroupTest, AHiddenOneDoesNothing) {
    places_[1].reset();
    EXPECT_FALSE(pinch(0.0F)) << "too far from the others";
    EXPECT_EQ(pinch(0.03F), 0U);
}

TEST_F(ButtonGroupTest, OnlyThePinchedOneGoesDownAndComesUpAgain) {
    const Ray ray{wire::Vec3{0, 0, 0}, wire::Vec3{0, 0, -1}};
    const HeldPinches held{.walking = Pinch{.number = 1, .ray = ray}, .other = {}};
    for (auto i = 0; i < 10; ++i) {
        static_cast<void>(frame(held));
    }
    EXPECT_FLOAT_EQ(buttons_.pressed(1), 1.0F);
    EXPECT_EQ(buttons_.pressed(0), 0.0F);
    for (auto i = 0; i < 30; ++i) {
        static_cast<void>(frame({}));
    }
    EXPECT_EQ(buttons_.pressed(1), 0.0F);
}

}  // namespace
}  // namespace vw::client
