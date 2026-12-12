#include "../Story/StoryWorld.hpp"

#include <VWBot/Friends/FriendMaker.hpp>
#include <VWBot/Story/Storyteller.hpp>

namespace vw::bot {
namespace {

class FriendMakerTest : public StoryWorld {
protected:
    void ask_and_wait(FriendMaker maker, std::chrono::milliseconds time) {
        ann().ask_land(land::AskFriend{bobs_id()});
        for (auto now = TimePoint{}; now < TimePoint{time};) {
            now += pass();
            maker.run(bob(), now);
        }
    }
    [[nodiscard]] PersonId bobs_id() { return Storyteller<Transport>::person_of(bob()); }
};

TEST_F(FriendMakerTest, AgreesAfterAWhileAndLetsThemCome) {
    FriendMaker maker{std::chrono::seconds{2}};
    ask_and_wait(maker, std::chrono::milliseconds{1900});
    EXPECT_EQ(ann().known().friends.state_of(bobs_id()), land::FriendState::YouAsked);
    ask_and_wait(maker, std::chrono::seconds{3});
    EXPECT_EQ(ann().known().friends.state_of(bobs_id()), land::FriendState::Friends);
    EXPECT_EQ(ann().known().friends.presence_of(bobs_id()).player, bob().player());
}

TEST_F(FriendMakerTest, NeverAgreesUnlessToldTo) {
    ask_and_wait(FriendMaker{}, std::chrono::seconds{5});
    EXPECT_EQ(ann().known().friends.state_of(bobs_id()), land::FriendState::YouAsked);
}

}  // namespace
}  // namespace vw::bot
