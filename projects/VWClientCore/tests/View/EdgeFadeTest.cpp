#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/View/EdgeFade.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 0.01F;

TEST(EdgeFadeTest, FadesInAndOut) {
    EdgeFade fade;
    auto last = 0.0F;
    const auto follow = [&](float metres_per_second, int frames) {
        for (int frame = 0; frame < frames; ++frame) {
            fade.follow(metres_per_second, kFrameSeconds);
            EXPECT_NEAR(fade.amount(), last, 0.06F);
            last = fade.amount();
        }
        return fade.amount();
    };
    EXPECT_FLOAT_EQ(follow(0.0F, 5), 0.0F);
    EXPECT_LT(follow(5.0F, 10), 0.5F);
    EXPECT_FLOAT_EQ(follow(5.0F, 25), 1.0F);
    EXPECT_NEAR(follow(Pace::kNormalWalk / 2, 30), 0.5F, 0.01F);
    EXPECT_FLOAT_EQ(follow(0.0F, 35), 0.0F);
}

}  // namespace
}  // namespace vw::client
