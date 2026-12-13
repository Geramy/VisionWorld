#include "../Story/StoryCity.hpp"
#include "../Story/StoryWorld.hpp"

#include <VWBot/Chat/MailStory.hpp>
#include <VWBot/Friends/FriendStory.hpp>
#include <VWBot/Friends/RemovalStory.hpp>
#include <VWBot/Inventory/GiftStory.hpp>

namespace vw::bot {
namespace {

class RemovalStoryTest : public StoryWorld {
protected:
    using Problems = std::vector<std::string>;

    [[nodiscard]] typename Storyteller<Transport>::LetTimePass passing() {
        return [this] { return pass(); };
    }
    [[nodiscard]] RemovalStory<Transport> removal() { return {ann(), bob(), passing()}; }
};

TEST_F(RemovalStoryTest, AFriendGetsTheLandAndNothingElseIsLeft) {
    EXPECT_EQ((FriendStory<Transport>{ann(), bob(), passing()}.build()), Problems{});
    EXPECT_EQ((MailStory<Transport>{ann(), bob(), passing()}.write()), Problems{});
    GiftStory<Transport> gifts{ann(), bob(), passing()};
    EXPECT_EQ(gifts.give(), Problems{});
    EXPECT_EQ(gifts.take(), Problems{});
    Storyteller<Transport> story{passing()};
    const auto before = story.person_of(ann());
    const auto city =
        AreaId{story.ask(ann(), land::ClaimCity{.place = StoryCity::of(ann()), .name = "Ann's City"}, "claim")};
    ASSERT_FALSE(mail_->waiting_for(story.person_of(bob()))->empty());

    EXPECT_EQ(removal().remove(true), Problems{});
    story.expect("Bob has the city", [&] {
        const auto& own = bob().known_land().own_land();
        return own && own->size() == 1 && own->front().area == city;
    });
    EXPECT_EQ(story.take_problems(), Problems{});
    EXPECT_TRUE(mail_->waiting_for(story.person_of(bob()))->empty());
    EXPECT_TRUE(inventories_->load(before)->entries.empty());
    EXPECT_EQ(inventories_->load(story.person_of(bob()))->entries.size(), 1U);

    start();
    EXPECT_EQ(removal().verify(), Problems{});
    EXPECT_NE(story.person_of(ann()), before);
}

TEST_F(RemovalStoryTest, AStrangerGetsNoLand) {
    Storyteller<Transport> story{passing()};
    const auto answer =
        story.answer_to(ann(), land::RemoveMe{story.person_of(bob())}, "being removed");
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->refusal(), land::Refusal::NoSuchPerson);
    EXPECT_EQ(removal().remove(false), Problems{});
    start();
    EXPECT_EQ(removal().verify(), Problems{});
}

}  // namespace
}  // namespace vw::bot
