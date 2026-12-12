#include "../Story/StoryWorld.hpp"

#include <VWBot/Chat/ChatStory.hpp>
#include <VWBot/Friends/FriendStory.hpp>

namespace vw::bot {
namespace {

class ChatStoryTest : public StoryWorld {
protected:
    [[nodiscard]] ChatStory<Transport> chat() {
        return {ann(), bob(), [this] { return pass(); }};
    }
    [[nodiscard]] FriendStory<Transport> friends() {
        return {ann(), bob(), [this] { return pass(); }};
    }
};

TEST_F(ChatStoryTest, PeopleNearbyReadEachOtherUntilOneBlocksTheOther) {
    EXPECT_EQ(chat().talk(), std::vector<std::string>{});
    start();
    EXPECT_EQ(friends().part(), std::vector<std::string>{});
    EXPECT_EQ(chat().talk_parted(), std::vector<std::string>{});
    start();
    EXPECT_EQ(chat().talk_parted(), std::vector<std::string>{});
}

}  // namespace
}  // namespace vw::bot
