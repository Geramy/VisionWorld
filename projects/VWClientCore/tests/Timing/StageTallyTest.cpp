#include <VWClientCore/Timing/StageTally.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(StageTallyTest, SaysWhatEachStageTook) {
    FrameStageTally tally;
    EXPECT_TRUE(tally.empty());
    for (int i = 0; i < 9; ++i) {
        tally.add({0.001, 0.002, 0.0, 0.0005, 0.003, 0.0001});
    }
    tally.add({0.001, 0.009, 0.0, 0.0005, 0.003, 0.0001});
    EXPECT_FALSE(tally.empty());
    const auto text = tally.summary();
    EXPECT_TRUE(text.starts_with("moving the world 1.00 ms (95% 1.00), waiting")) << text;
    EXPECT_NE(text.find("draw on 2.00 ms (95% 9.00)"), std::string::npos) << text;
    EXPECT_TRUE(text.ends_with("handing over 0.10 ms (95% 0.10)")) << text;
}

TEST(StageTallyTest, SaysWhyOnePictureTookLong) {
    EXPECT_EQ(FrameStageTally::in_words({0.0002, 0.0, 0.0011, 0.0, 0.0431, 0.0}), "finding the head 1.1 ms, drawing 43.1 ms");
}

TEST(StageTallyTest, SaysWhatTheGraphicsChipDid) {
    ChipStageTally tally;
    tally.add({0.002, 0.005, 0.0, 0.0003});
    EXPECT_EQ(tally.summary(), "corners of the world 2.00 ms (95% 2.00), its pixels 5.00 ms (95% 5.00), "
                               "corners of the areas to look at 0.00 ms (95% 0.00), their pixels 0.30 ms (95% 0.30)");
}

}  // namespace
}  // namespace vw::client
