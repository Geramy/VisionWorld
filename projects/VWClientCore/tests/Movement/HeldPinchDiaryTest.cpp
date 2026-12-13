#include <VWClientCore/Movement/HeldPinchDiary.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

Ray look(float degrees_right) {
    const auto angle = degrees_right * kDegree;
    return {{0, 1.5F, 0}, {std::sin(angle), 0, -std::cos(angle)}};
}

class HeldPinchDiaryTest : public testing::Test {
protected:
    /// The whole line about a pinch that goes on like this for half a second.
    std::string line(PinchUse use, const HeldPinchDiary::Scene& scene, float seconds = 0.5F) {
        const Pinch pinch{.number = ++count_, .ray = look(0), .use = use, .hand = Hand::Left};
        EXPECT_FALSE(diary_.update(pinch, scene, 0.1F));
        EXPECT_FALSE(diary_.update(pinch, scene, seconds));
        const auto line = diary_.update(std::nullopt, scene, 0.1F);
        EXPECT_TRUE(line);
        return line.value_or("");
    }
    static bool has(const std::string& line, std::string_view words) {
        return line.find(words) != std::string::npos;
    }

    HeldPinchDiary diary_;
    std::uint32_t count_ = 0;
};

TEST_F(HeldPinchDiaryTest, TellsTheMostThatHandHeadAndRayMoved) {
    Pinch pinch{.number = 1, .ray = look(0), .ray_now = look(0), .hand = Hand::Right};
    EXPECT_FALSE(diary_.update(pinch, {}, 5.0F)) << "time before the pinch does not count";
    pinch.ray_now = look(12);
    pinch.x = 0.05F;
    EXPECT_FALSE(diary_.update(pinch, {.head = {.yaw = 20 * kDegree}}, 0.2F));
    pinch.ray_now = look(3);
    pinch.x = 0.01F;
    EXPECT_FALSE(diary_.update(pinch, {}, 0.2F));
    pinch.ray_now.reset();
    EXPECT_FALSE(diary_.update(pinch, {}, 0.2F));

    const auto line = diary_.update(std::nullopt, {}, 0.2F);
    ASSERT_TRUE(line);
    EXPECT_TRUE(line->starts_with("Pinch 1 of the right hand, which does both, 0.60 s: looked 0 degrees ")) << *line;
    EXPECT_TRUE(line->ends_with("The ray was there in 3 of 4 frames and turned 12.0 degrees, "
                                "the hand moved 5.0 cm, the head turned 20.0 degrees")) << *line;
    EXPECT_FALSE(diary_.update(std::nullopt, {}, 0.2F));
}

TEST_F(HeldPinchDiaryTest, TellsTheNearestButtonAndWhoTookIt) {
    const auto at = [](float degrees) {
        const auto way = look(degrees).direction;
        return ButtonGroup::Place{RoundTarget{{way.x() * 2, 1.5F, way.z() * 2}, {0.05F, 0, 0}, {0, 0.05F, 0}}};
    };
    const std::array places{at(-9), ButtonGroup::Place{}, at(4)};
    constexpr std::array<std::string_view, 3> kNames{"menu", "friends", "chat"};
    const auto text = line(PinchUse::Clicks, {.buttons = places, .names = kNames, .taker = "a round button"});
    EXPECT_TRUE(has(text, "4.0 degrees beside the button chat; a round button took it.")) << text;
    EXPECT_TRUE(has(line(PinchUse::Clicks, {}), "no button was there; nobody took it."));
}

TEST_F(HeldPinchDiaryTest, NamesTheButtonThatWasLitAndARayThatBeganElsewhere) {
    const auto at = [](float x, std::uint64_t area) {
        return ButtonGroup::Place{RoundTarget{{x, 1.5F, -2}, {0.05F, 0, 0}, {0, 0.05F, 0}, area}};
    };
    const std::array places{at(0, 5), at(0.1F, 6)};
    constexpr std::array<std::string_view, 2> kNames{"menu", "microphone"};
    const HeadPose head{.y = 1.5F};
    const Ray far{{0, 1.5F, -900}, {0, 0, -1}};
    const auto held = HeldPinches{.walking = {}, .other = Pinch{.number = 1, .ray = far, .area = 6}}.from_eyes(head);
    static_cast<void>(diary_.update(held.other, {.head = head, .buttons = places, .names = kNames}, 0.1F));
    const auto line = diary_.update(std::nullopt, {}, 0.1F);
    ASSERT_TRUE(line);
    EXPECT_TRUE(has(*line, "(the system's ray began 900 m ahead), 2.9 degrees beside the lit button microphone")) << *line;
}

TEST_F(HeldPinchDiaryTest, TellsHowFarItWalkedOrWhyNot) {
    EXPECT_TRUE(has(line(PinchUse::Moves, {.walk = {.metres = 0.4F, .is_asked = true}}), 
                    "it walked 0.80 m, moving after 0.50 s, until the fingers opened"));
    EXPECT_TRUE(has(line(PinchUse::Moves, {.walk = {.is_asked = true}}), "something blocks the way"));
    EXPECT_TRUE(has(line(PinchUse::Moves, {.walk = {.is_travelling = true}}), "on the way to another place"));
    EXPECT_TRUE(has(line(PinchUse::Moves, {}), "nothing there to walk to"));
    EXPECT_TRUE(has(line(PinchUse::Moves, {}, 0.05F), "too short"));
    EXPECT_TRUE(has(line(PinchUse::Moves, {.walk = {.metres = 0.4F, .was_put_back = true}}),
                    "opened, and the server put the player back 2 times"));
}

TEST_F(HeldPinchDiaryTest, TheNextPinchStartsAnew) {
    static_cast<void>(diary_.update(Pinch{.number = 1}, {}, 0.1F));
    EXPECT_TRUE(diary_.update(Pinch{.number = 2, .x = 1.0F}, {}, 0.1F)) << "also without a pause";
    static_cast<void>(diary_.update(Pinch{.number = 2, .x = 1.0F}, {}, 0.5F));
    const auto line = diary_.update(Pinch{.number = 3}, {}, 0.1F);
    ASSERT_TRUE(line);
    EXPECT_TRUE(has(*line, "0.50 s: came without a look; "));
    EXPECT_TRUE(has(*line, "in 0 of 2 frames"));
    EXPECT_TRUE(has(*line, "hand moved 0.0 cm"));
}

}  // namespace
}  // namespace vw::client
