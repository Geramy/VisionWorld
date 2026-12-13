#include <VWClientCore/Movement/HeldPinchDiary.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

Ray look(float degrees_right) {
    const auto angle = degrees_right * kDegree;
    return {{0, 1.5F, 0}, {std::sin(angle), 0, -std::cos(angle)}};
}

TEST(HeldPinchDiaryTest, TellsTheMostThatHandHeadAndRayMoved) {
    HeldPinchDiary diary;
    Pinch pinch{.number = 1, .ray = look(0), .ray_now = look(0), .hand = Hand::Right};
    EXPECT_FALSE(diary.update(pinch, {}, 5.0F)) << "time before the pinch does not count";
    pinch.ray_now = look(12);
    pinch.x = 0.05F;
    EXPECT_FALSE(diary.update(pinch, {.yaw = 20 * kDegree}, 0.2F));
    pinch.ray_now = look(3);
    pinch.x = 0.01F;
    EXPECT_FALSE(diary.update(pinch, {}, 0.2F));
    pinch.ray_now.reset();
    EXPECT_FALSE(diary.update(pinch, {}, 0.2F));

    const auto line = diary.update(std::nullopt, {}, 0.2F);
    ASSERT_TRUE(line);
    EXPECT_EQ(*line,
              "Held a pinch of the right hand that does both for 0.6 s: the ray was there in 3 of 4 frames and turned 12.0 degrees, "
              "the hand moved 5.0 cm, the head turned 20.0 degrees");
    EXPECT_FALSE(diary.update(std::nullopt, {}, 0.2F));
}

TEST(HeldPinchDiaryTest, AClickIsNotWorthALineAndTheNextPinchStartsAnew) {
    HeldPinchDiary diary;
    static_cast<void>(diary.update(Pinch{.number = 1}, {}, 0.1F));
    static_cast<void>(diary.update(Pinch{.number = 1}, {}, 0.1F));
    EXPECT_FALSE(diary.update(Pinch{.number = 2, .x = 1.0F}, {}, 0.1F));
    static_cast<void>(diary.update(Pinch{.number = 2, .x = 1.0F}, {}, 0.5F));
    const auto line = diary.update(Pinch{.number = 3}, {}, 0.1F);
    ASSERT_TRUE(line);
    EXPECT_NE(line->find("0.5 s: the ray was there in 0 of 2 frames"), std::string::npos) << *line;
    EXPECT_NE(line->find("hand moved 0.0 cm"), std::string::npos) << *line;
}

}  // namespace
}  // namespace vw::client
