#include <VWClientCore/Threads/LatestValue.hpp>

#include <gtest/gtest.h>

#include <thread>
#include <vector>

namespace vw::client {
namespace {

TEST(LatestValueTest, GivesEachValueOnceAndOnlyTheNewest) {
    LatestValue<int> value;
    EXPECT_EQ(value.take(), nullptr);

    value.publish(1);
    value.publish(2);
    const auto* taken = value.take();
    ASSERT_NE(taken, nullptr);
    EXPECT_EQ(*taken, 2);
    EXPECT_EQ(value.take(), nullptr);

    value.publish(3);
    value.publish(4);
    EXPECT_EQ(*taken, 2);
    EXPECT_EQ(*value.take(), 4);
}

TEST(LatestValueTest, NeverShowsAValueThatIsStillBeingWritten) {
    constexpr int kLast = 20'000;
    LatestValue<std::vector<int>> value;
    std::thread writer{[&] {
        for (int i = 1; i <= kLast; ++i) {
            value.publish(std::vector<int>(16, i));
        }
    }};

    int newest = 0;
    int mistakes = 0;
    while (newest < kLast) {
        if (const auto* taken = value.take()) {
            mistakes += *taken == std::vector<int>(16, taken->front()) ? 0 : 1;
            mistakes += taken->front() > newest ? 0 : 1;
            newest = taken->front();
        }
    }
    writer.join();
    EXPECT_EQ(mistakes, 0);
}

}  // namespace
}  // namespace vw::client
