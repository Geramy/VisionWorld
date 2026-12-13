#include <VWServer/App/StepTimes.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

using std::chrono::microseconds;
using std::chrono::milliseconds;

TEST(StepTimesTest, SaysTheMiddleAndTheLongest) {
    StepTimes times;
    for (auto i = 0; i < 97; ++i) {
        times.add(microseconds{2'003});
    }
    times.add(milliseconds{4});
    times.add(milliseconds{4});
    times.add(milliseconds{700});

    EXPECT_EQ(times.text(), "2.01 ms in the middle, 95 % below 2.01 ms, the longest 700.00 ms");
}

TEST(StepTimesTest, NeverSaysMoreThanTheLongest) {
    StepTimes times;
    times.add(milliseconds{900});
    EXPECT_EQ(times.text(), "900.00 ms in the middle, 95 % below 900.00 ms, the longest 900.00 ms");
}

TEST(StepTimesTest, NothingTookNoTime) {
    EXPECT_EQ(StepTimes{}.text(), "0.00 ms in the middle, 95 % below 0.00 ms, the longest 0.00 ms");
}

}  // namespace
}  // namespace vw::server
