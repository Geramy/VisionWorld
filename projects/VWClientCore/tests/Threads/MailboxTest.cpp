#include <VWClientCore/Threads/Mailbox.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <thread>

namespace vw::client {
namespace {

TEST(MailboxTest, KeepsTheOrderAndSaysWhenItIsFull) {
    Mailbox<int, 2> box;
    EXPECT_FALSE(box.take());
    EXPECT_TRUE(box.post(1));
    EXPECT_TRUE(box.post(2));
    EXPECT_FALSE(box.post(3));
    EXPECT_EQ(box.take(), 1);
    EXPECT_TRUE(box.post(4));
    EXPECT_EQ(box.take(), 2);
    EXPECT_EQ(box.take(), 4);
    EXPECT_FALSE(box.take());
}

TEST(MailboxTest, LosesNothingBetweenTwoThreads) {
    constexpr int kCount = 20'000;
    Mailbox<std::unique_ptr<int>> box;
    std::jthread writer{[&] {
        for (int i = 0; i < kCount; ++i) {
            while (!box.post(std::make_unique<int>(i))) {
                std::this_thread::yield();
            }
        }
    }};
    for (int i = 0; i < kCount;) {
        if (const auto value = box.take()) {
            ASSERT_EQ(**value, i);
            ++i;
        } else {
            std::this_thread::yield();
        }
    }
}

}  // namespace
}  // namespace vw::client
