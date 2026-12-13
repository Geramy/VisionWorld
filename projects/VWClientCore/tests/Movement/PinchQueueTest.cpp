#include <VWClientCore/Movement/PinchQueue.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

HeldPinches holding(std::uint32_t number, float x) {
    return {.walking = {}, .other = Pinch{.number = number, .x = x}};
}

TEST(PinchQueueTest, APinchBetweenTwoFramesIsNotLost) {
    PinchQueue queue;
    queue.put(holding(1, 0.0F));
    queue.put({});
    queue.put(holding(2, 0.0F));
    EXPECT_EQ(queue.take()->other->number, 1U);
    EXPECT_FALSE(queue.take()->other);
    EXPECT_EQ(queue.take()->other->number, 2U);
    EXPECT_FALSE(queue.take());
}

TEST(PinchQueueTest, OnlyTheNewestPlaceOfAHeldPinchCounts) {
    PinchQueue queue;
    queue.put(holding(1, 0.1F));
    queue.put(holding(1, 0.2F));
    EXPECT_EQ(queue.take()->other->x, 0.2F);
    EXPECT_FALSE(queue.take());
}

}  // namespace
}  // namespace vw::client
