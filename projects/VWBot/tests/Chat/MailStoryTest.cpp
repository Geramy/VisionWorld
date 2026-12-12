#include "../Story/StoryWorld.hpp"

#include <VWBot/Chat/MailStory.hpp>
#include <VWBot/Friends/FriendStory.hpp>

namespace vw::bot {
namespace {

class MailStoryTest : public StoryWorld {
protected:
    [[nodiscard]] MailStory<Transport> mail() {
        return {ann(), bob(), [this] { return pass(); }};
    }
    [[nodiscard]] FriendStory<Transport> friends() {
        return {ann(), bob(), [this] { return pass(); }};
    }
};

TEST_F(MailStoryTest, MessagesWaitThroughARestartUntilTheyAreRead) {
    using Problems = std::vector<std::string>;
    EXPECT_EQ(friends().build(), Problems{});
    EXPECT_EQ(mail().write(), Problems{});
    start();
    EXPECT_EQ(mail().read(), Problems{});
    start();
    EXPECT_EQ(mail().read_nothing(), Problems{});
    EXPECT_EQ(friends().part(), Problems{});
    EXPECT_EQ(mail().write_parted(), Problems{});
}

}  // namespace
}  // namespace vw::bot
