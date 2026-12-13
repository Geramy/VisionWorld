#include <VWClientCore/Timing/ArrivalTally.hpp>

#include <gtest/gtest.h>

#include <limits>
#include <string>
#include <vector>

namespace vw::client {
namespace {

TEST(ArrivalTallyTest, TellsHowLatePicturesWere) {
    constexpr std::uint16_t kTicksPerSecond = 10;
    ArrivalTally tally;
    const auto first = std::numeric_limits<std::uint32_t>::max();
    tally.add(first, kTicksPerSecond, 5.0, {});
    tally.add(first + 1, kTicksPerSecond, 5.09, {});
    tally.add(first + 4, kTicksPerSecond, 5.45, {});
    tally.add(first + 3, kTicksPerSecond, 5.46, {});
    tally.add(first + 5, kTicksPerSecond, 5.49, {});

    EXPECT_EQ(tally.count(), 3U);
    EXPECT_NEAR(tally.lasted(), 0.49, 1e-9);
    EXPECT_EQ(tally.summary(),
              "3 pictures of others, 2 missing, apart half 90, 99% 360, longest 360 ms, "
              "late half 10, 99% 60, worst 60 ms, 1 gaps over 100 ms");
}

TEST(ArrivalTallyTest, TwoPicturesAtOnceAreNotALoss) {
    ArrivalTally tally;
    tally.add(10, 30, 0.0, {});
    const std::vector<Sighting> recent{{.tick = 11}, {.tick = 11}, {.tick = 13}};
    tally.add(13, 30, 0.1, recent);
    EXPECT_NE(tally.summary().find(" 1 missing"), std::string::npos) << tally.summary();
}

TEST(ArrivalTallyTest, HasSomethingToSayWithoutPictures) {
    EXPECT_FALSE(ArrivalTally{}.summary().empty());
}

}  // namespace
}  // namespace vw::client
