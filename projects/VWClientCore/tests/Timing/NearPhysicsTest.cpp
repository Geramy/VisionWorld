#include <VWClientCore/Timing/NearPhysics.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(NearPhysicsTest, KeepsAboutHalfOfTheThingsAwake) {
    const auto result = NearPhysics::measure(60, 600, false);
    EXPECT_GT(result.awake, 15.0);
    EXPECT_LT(result.awake, 45.0);
    EXPECT_GT(result.step.median, 0.0);
    EXPECT_LE(result.step.median, result.step.slow);
    EXPECT_LE(result.step.slow, result.step.worst);
    EXPECT_GT(result.again.median, 0.0);
    EXPECT_NE(result.line().find("near 60 things"), std::string::npos);
}

}  // namespace
}  // namespace vw::client
