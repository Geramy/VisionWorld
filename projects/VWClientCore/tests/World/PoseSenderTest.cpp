#include <VWClientCore/World/PoseSender.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

/// How many poses go out in two seconds at 60 polls a second, when `move` changes them.
template <typename Move>
int sent_in_two_seconds(const Move& move) {
    PoseSender sender;
    std::optional body{avatar::TrackedBody{.yaw = 0.0F, .eyes = {0.0F, 1.6F, 0.0F}}};
    body->left = avatar::TrackedHand{.wrist = {0.3F, 1.2F, 0.3F}};
    auto count = 0;
    for (int poll = 0; poll < 120; ++poll) {
        move(*body, static_cast<float>(poll));
        count += sender.next(body, poll / 60.0) != nullptr ? 1 : 0;
    }
    return count;
}

TEST(PoseSenderTest, TellsTenTimesASecondWhatMoves) {
    EXPECT_EQ(sent_in_two_seconds([](auto& body, float poll) { body.left->wrist.x = 0.01F * poll; }), 20);
    EXPECT_EQ(sent_in_two_seconds([](auto& body, float poll) { body.left->fingers[2] = 0.05F * poll; }), 20);
    EXPECT_EQ(sent_in_two_seconds([](auto& body, float poll) { body.yaw = 0.02F * poll; }), 20);
}

TEST(PoseSenderTest, TellsNowAndThenThatSomeoneKeepsStill) {
    EXPECT_EQ(sent_in_two_seconds([](auto&, float) {}), 4);
    // The cameras are never quite sure.
    EXPECT_EQ(sent_in_two_seconds([](auto& body, float poll) {
                  body.left->wrist.x = 0.3F + (static_cast<int>(poll) % 2 == 0 ? 0.002F : 0.0F);
              }),
              4);
}

TEST(PoseSenderTest, TellsNothingOfSomeoneWhoShowsNothing) {
    PoseSender sender;
    EXPECT_EQ(sender.next(std::nullopt, 0.0), nullptr);
    EXPECT_NE(sender.next(avatar::TrackedBody{}, 0.1), nullptr);
    EXPECT_EQ(sender.next(std::nullopt, 5.0), nullptr);
}

}  // namespace
}  // namespace vw::client
