#include "../Story/StoryWorld.hpp"

#include <VWBot/Chat/SmallTalk.hpp>

#include <string>
#include <vector>

namespace vw::bot {
namespace {

class SmallTalkTest : public StoryWorld {
protected:
    /// What Ann reads in this time, with Bob as the bot.
    std::vector<std::string> read_for(SmallTalk& bob_talks, std::chrono::seconds time) {
        std::vector<std::string> read;
        for (const auto ends_at = clock_ + time; clock_ < ends_at;) {
            const auto step = pass();
            clock_ += step;
            // The server sends away who is silent for long.
            for (auto* who : {&ann(), &bob()}) {
                who->move_by({}, std::chrono::duration<float>(step).count(), 0);
            }
            bob_talks.run(bob(), clock_);
            for (const auto& message : ann().known().chat.take_messages()) {
                read.push_back(message.text);
            }
        }
        return read;
    }
    void say(const std::string& text) {
        ann().ask(client::ChatDraft{chat::Nearby{}, text});
    }

    TimePoint clock_{std::chrono::hours{1}};
};

TEST_F(SmallTalkTest, AnswersAfterAWhileAndThenRests) {
    SmallTalk talk{std::chrono::seconds{2}};
    say("Is anybody here?");
    EXPECT_TRUE(read_for(talk, std::chrono::seconds{1}).empty());
    EXPECT_EQ(read_for(talk, std::chrono::seconds{3}),
              std::vector<std::string>{std::string{SmallTalk::phrase(0)}});
    say("And again?");
    EXPECT_TRUE(read_for(talk, std::chrono::seconds{4}).empty());
    EXPECT_TRUE(read_for(talk, SmallTalk::kPause).empty());
    say("And now?");
    EXPECT_EQ(read_for(talk, std::chrono::seconds{4}),
              std::vector<std::string>{std::string{SmallTalk::phrase(1)}});
}

TEST_F(SmallTalkTest, DoesNotAnswerAnotherBot) {
    SmallTalk talk{std::chrono::seconds{1}};
    say(std::string{SmallTalk::phrase(3)});
    EXPECT_TRUE(read_for(talk, std::chrono::seconds{5}).empty());
}

TEST_F(SmallTalkTest, IsSilentUnlessToldToTalk) {
    SmallTalk talk;
    say("Is anybody here?");
    EXPECT_TRUE(read_for(talk, std::chrono::seconds{5}).empty());
}

}  // namespace
}  // namespace vw::bot
