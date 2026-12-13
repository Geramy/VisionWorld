#include <VWClientCore/Hud/HudWake.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class HudWakeTest : public testing::Test {
protected:
    void pass(float seconds, bool is_wanted = false) {
        constexpr float kFrame = 1.0F / 90.0F;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            wake_.update(is_wanted, kFrame);
        }
    }

    HudWake wake_;
};

TEST_F(HudWakeTest, RestsByItself) {
    pass(5);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, WakesSoftlyWhenItIsUsed) {
    pass(0.1F, true);
    EXPECT_GT(wake_.amount(), 0);
    EXPECT_LT(wake_.amount(), 1);
    pass(0.12F, true);
    EXPECT_EQ(wake_.amount(), 1);
}

TEST_F(HudWakeTest, StaysForAMomentAfterwards) {
    pass(0.3F, true);
    pass(2.5F);
    EXPECT_EQ(wake_.amount(), 1);
    pass(1.5F);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, StaysWhileItIsWanted) {
    pass(60, true);
    EXPECT_EQ(wake_.amount(), 1);
}

}  // namespace
}  // namespace vw::client
