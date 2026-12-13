#include <VWVoice/People/Earshot.hpp>

#include <gtest/gtest.h>

namespace vw::voice {
namespace {

TEST(EarshotTest, VoicesFadeWithDistanceUntilTheyAreGone) {
    EXPECT_FLOAT_EQ(Earshot::gain(0.0F), 1.0F);
    EXPECT_FLOAT_EQ(Earshot::gain(1.5F), 1.0F);
    EXPECT_FLOAT_EQ(Earshot::gain(3.0F), 0.5F);
    EXPECT_FLOAT_EQ(Earshot::gain(Earshot::kFarthest), 0.0F);
    EXPECT_FLOAT_EQ(Earshot::gain(1'000.0F), 0.0F);
    for (float metres = 0.0F; metres < 30.0F; metres += 0.1F) {
        EXPECT_LE(Earshot::gain(metres + 0.1F), Earshot::gain(metres));
    }
}

}  // namespace
}  // namespace vw::voice
