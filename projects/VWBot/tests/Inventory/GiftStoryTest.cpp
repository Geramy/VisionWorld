#include "../Story/StoryWorld.hpp"

#include <VWBot/Friends/FriendStory.hpp>
#include <VWBot/Inventory/GiftStory.hpp>

namespace vw::bot {
namespace {

class GiftStoryTest : public StoryWorld {
protected:
    [[nodiscard]] GiftStory<Transport> story() {
        return {ann(), bob(), [this] { return pass(); }};
    }
    [[nodiscard]] FriendStory<Transport> friends() {
        return {ann(), bob(), [this] { return pass(); }};
    }
};

TEST_F(GiftStoryTest, AGiftWaitsThroughARestartUntilItIsTaken) {
    ASSERT_EQ(friends().build(), std::vector<std::string>{});
    EXPECT_EQ(story().give(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify_given(), std::vector<std::string>{});
    EXPECT_EQ(story().take(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
