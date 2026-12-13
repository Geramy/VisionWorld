#include <VWVoice/Exchange/PoseExchange.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::voice {
namespace {

using namespace std::chrono_literals;

constexpr PlayerId kAnn{1};

class PoseExchangeTest : public testing::Test {
protected:
    /// A second with 100 frames and 200 steps. Returns how many poses Ann gets.
    int sent_to_ann(float metres, bool moves) {
        int count = 0;
        for (int step = 0; step < 200; ++step) {
            now_ += 5ms;
            if (step % 2 == 0) {
                body_.yaw += moves ? 0.001F : 0.0F;
                poses_.show({++time_, body_}, {{kAnn, metres}});
            }
            count += due();
        }
        return count;
    }
    int due() {
        int count = 0;
        poses_.send_due(ann_, now_, [&](PlayerId to, const packets::VWPosePacket& pose) {
            EXPECT_EQ(to, kAnn);
            EXPECT_EQ(pose.body(), body_);
            ++count;
        });
        return count;
    }

    std::vector<net::Neighbour> ann_{{.player = kAnn, .endpoint = {}, .local_endpoints = {}}};
    PoseExchange poses_;
    avatar::TrackedBody body_;
    std::uint32_t time_ = 0;
    TimePoint now_ = TimePoint{} + 1h;
};

TEST_F(PoseExchangeTest, GoesMoreOftenToThoseCloseBy) {
    EXPECT_NEAR(sent_to_ann(2.0F, true), 30, 2);
    EXPECT_NEAR(sent_to_ann(15.0F, true), 10, 1);
    EXPECT_EQ(sent_to_ann(26.0F, true), 0);
}

TEST_F(PoseExchangeTest, SomeoneWhoHoldsStillCostsLittle) {
    EXPECT_NEAR(sent_to_ann(2.0F, false), 2, 1);
}

TEST_F(PoseExchangeTest, EndsWhenTheHeadsetIsOff) {
    EXPECT_GT(sent_to_ann(2.0F, true), 0);
    now_ += 1s;
    EXPECT_EQ(due(), 0);
}

TEST_F(PoseExchangeTest, NothingGoesToSomebodyWhoseDistanceNobodyKnows) {
    poses_.show({1, body_}, {});
    EXPECT_EQ(due(), 0);
}

TEST_F(PoseExchangeTest, HandsOverWhatNeighboursShow) {
    body_.yaw = 1.0F;
    poses_.hear(kAnn, {7, body_}, now_);
    poses_.hear(kAnn, {8, body_}, now_ + 33ms);
    const auto heard = poses_.take();
    ASSERT_EQ(heard.size(), 2U);
    EXPECT_EQ(heard[1].from, kAnn);
    EXPECT_EQ(heard[1].pose.time_ms(), 8U);
    EXPECT_EQ(heard[1].arrived_at, now_ + 33ms);
    EXPECT_TRUE(poses_.take().empty());
}

}  // namespace
}  // namespace vw::voice
