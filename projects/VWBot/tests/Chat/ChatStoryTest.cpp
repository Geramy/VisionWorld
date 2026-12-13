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

TEST_F(ChatStoryTest, AReportArrivesWithWhatTheServerKnowsToBeTrue) {
    ASSERT_EQ(chat().report(), std::vector<std::string>{});
    ASSERT_EQ(mail_->reports().size(), 1U);
    const auto& filed = mail_->reports().front();
    EXPECT_EQ(filed.reporter, Storyteller<Transport>::person_of(ann()));
    EXPECT_EQ(filed.report.person, Storyteller<Transport>::person_of(bob()));
    ASSERT_EQ(filed.report.messages.size(), 1U) << "its seal did not arrive";
    EXPECT_EQ(filed.report.messages.front().text, "Go away!");
}

}  // namespace
}  // namespace vw::bot
