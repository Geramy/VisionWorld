#include "../Story/StoryWorld.hpp"

#include <VWBot/Friends/FriendStory.hpp>

namespace vw::bot {
namespace {

class FriendStoryTest : public StoryWorld {
protected:
    [[nodiscard]] FriendStory<Transport> story() {
        return {ann(), bob(), [this] { return pass(); }};
    }
};

TEST_F(FriendStoryTest, FriendsAndBlocksLastThroughARestart) {
    EXPECT_EQ(story().build(), std::vector<std::string>{});
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify(), std::vector<std::string>{});
    EXPECT_EQ(story().part(), std::vector<std::string>{});
    EXPECT_EQ(story().verify_parted(), std::vector<std::string>{});
    start();
    EXPECT_EQ(story().verify_parted(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
