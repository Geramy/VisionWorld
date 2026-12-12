#include <VWClientCore/Options/HoldStill.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrame = 1.0F / 90.0F;

Pinch pinch(std::uint32_t number) {
    return {.number = number};
}

/// How often a hold was completed within `seconds`.
int completed(HoldStill& hold, const std::optional<Pinch>& held, float seconds,
              bool is_walking = false) {
    int count = 0;
    for (float passed = 0.0F; passed < seconds; passed += kFrame) {
        count += hold.update(held, is_walking, kFrame) ? 1 : 0;
    }
    return count;
}

TEST(HoldStillTest, CompletesOnceAfterHalfASecond) {
    HoldStill hold;
    EXPECT_EQ(completed(hold, pinch(1), 0.45F), 0);
    EXPECT_EQ(completed(hold, pinch(1), 0.1F), 1);
    EXPECT_EQ(completed(hold, pinch(1), 5.0F), 0) << "it must be let go first";
    EXPECT_EQ(completed(hold, {}, 0.1F), 0);
    EXPECT_EQ(completed(hold, pinch(2), 0.6F), 1);
}

TEST(HoldStillTest, FillsTheRingSteadilyAfterAQuietStart) {
    HoldStill hold;
    float before = 0.0F;
    for (float passed = 0.0F; passed < 0.48F; passed += kFrame) {
        EXPECT_FALSE(hold.update(pinch(1), false, kFrame));
        EXPECT_GE(hold.progress(), before);
        EXPECT_LE(hold.progress(), 1.0F);
        if (passed < HoldStill::kQuietSeconds) {
            EXPECT_EQ(hold.progress(), 0.0F);
        }
        before = hold.progress();
    }
    EXPECT_GT(before, 0.85F);
}

TEST(HoldStillTest, ForgetsQuickPinches) {
    HoldStill hold;
    for (std::uint32_t number = 1; number < 20; ++number) {
        EXPECT_EQ(completed(hold, pinch(number), 0.3F), 0);
        EXPECT_FALSE(hold.update({}, false, kFrame));
        EXPECT_EQ(hold.progress(), 0.0F);
    }
}

TEST(HoldStillTest, ForgetsAPinchThatHasWalked) {
    HoldStill hold;
    EXPECT_EQ(completed(hold, pinch(1), 0.3F), 0);
    EXPECT_EQ(completed(hold, pinch(1), 0.1F, true), 0);
    EXPECT_EQ(hold.progress(), 0.0F);
    EXPECT_EQ(completed(hold, pinch(1), 5.0F), 0) << "coming to rest does not help";
    EXPECT_EQ(completed(hold, pinch(2), 0.6F), 1);
}

TEST(HoldStillTest, IsNotFooledByAFrameThatComesLate) {
    HoldStill hold;
    EXPECT_FALSE(hold.update(pinch(1), false, kFrame));
    EXPECT_FALSE(hold.update(pinch(1), false, 2.0F));
}

}  // namespace
}  // namespace vw::client
