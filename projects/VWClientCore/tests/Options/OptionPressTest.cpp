#include <VWClientCore/Options/OptionPress.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class OptionPressTest : public testing::Test {
protected:
    OptionPressTest() {
        hold(pinch(1, {}));
        press_.begin(pinches_);
    }

    /// Looks from the origin.
    static Ray at(const wire::Vec3& place) { return {{0, 0, 0}, place}; }

    static Pinch pinch(std::uint32_t number, const std::optional<Ray>& ray, float x = 0.0F) {
        return {.number = number, .x = x, .ray = ray};
    }

    OptionPress::Result hold(const std::optional<Pinch>& pinch) {
        pinches_.update({.walking = {}, .other = pinch});
        return press_.update(pinches_, board_);
    }

    Ray row(std::size_t index) const { return at(board_.row(index).centre); }

    OptionBoard board_{{{0, 0, 0}, {0, 0, -1}}, 5.0F, 0.0F, OptionBoard::Side::Right, {3}};
    PinchClaims pinches_;
    OptionPress press_;
};

TEST_F(OptionPressTest, TheHoldThatOpenedTheOptionsChoosesNothing) {
    const auto still = hold(pinch(1, row(0)));
    EXPECT_FALSE(still.chosen || still.is_beside);
    const auto over = hold({});
    EXPECT_FALSE(over.chosen || over.is_beside);
}

TEST_F(OptionPressTest, ChoosesWhenTheHandLetsGo) {
    EXPECT_FALSE(hold(pinch(2, row(1))).chosen);
    EXPECT_EQ(press_.pressed(), 1U);
    EXPECT_FALSE(pinches_.unclaimed().other) << "it must not walk";
    EXPECT_EQ(hold({}).chosen, 1U);
    EXPECT_FALSE(press_.pressed());
    EXPECT_FALSE(hold({}).chosen);
}

TEST_F(OptionPressTest, AHandThatMovesAwayChoosesNothing) {
    EXPECT_FALSE(hold(pinch(2, row(1))).chosen);
    EXPECT_FALSE(hold(pinch(2, row(1), 0.1F)).chosen);
    const auto over = hold({});
    EXPECT_FALSE(over.chosen || over.is_beside);
}

TEST_F(OptionPressTest, APinchBesideIsFree) {
    EXPECT_TRUE(hold(pinch(2, at({0, 0, -1}))).is_beside);
    EXPECT_TRUE(pinches_.unclaimed().other);
    EXPECT_FALSE(hold(pinch(2, at({0, 0, -1}))).is_beside) << "once for each pinch";
}

}  // namespace
}  // namespace vw::client
