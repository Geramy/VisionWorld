#include <VWBot/Crowd/ElbowRoom.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace vw::bot {
namespace {

TEST(ElbowRoomTest, NobodyNearChangesNothing) {
    const std::array others{wire::Vec3{5.0F, 0.0F, 0.0F}};
    const auto step = ElbowRoom::around({0.1F, 0.0F, 0.2F}, others);
    EXPECT_FLOAT_EQ(step.x(), 0.1F);
    EXPECT_FLOAT_EQ(step.z(), 0.2F);
}

TEST(ElbowRoomTest, WalksAroundSomeoneInTheWay) {
    constexpr float kStep = 0.05F;
    float x = -5.0F;
    float z = 0.01F;
    for (int i = 0; i < 400; ++i) {
        const std::array others{wire::Vec3{-x, 0.0F, -z}};
        const auto step = ElbowRoom::around({kStep, 0.0F, 0.0F}, others);
        x += step.x();
        z += step.z();
        EXPECT_GT(std::hypot(x, z), ElbowRoom::kMetres - 0.01F);
    }
    EXPECT_GT(x, 5.0F) << "it must get past";
}

TEST(ElbowRoomTest, MayLeaveSomeoneWhoIsTooNear) {
    const std::array others{wire::Vec3{0.3F, 0.0F, 0.0F}};
    EXPECT_FLOAT_EQ(ElbowRoom::around({-0.1F, 0.0F, 0.0F}, others).x(), -0.1F);
}

TEST(ElbowRoomTest, WaitsWhenHemmedIn) {
    const std::array others{wire::Vec3{1.2F, 0.0F, 0.0F}, wire::Vec3{0.0F, 0.0F, 1.2F},
                                wire::Vec3{0.0F, 0.0F, -1.2F}};
    const auto step = ElbowRoom::around({0.1F, 0.0F, 0.0F}, others);
    EXPECT_EQ(std::hypot(step.x(), step.z()), 0.0F);
}

}  // namespace
}  // namespace vw::bot
