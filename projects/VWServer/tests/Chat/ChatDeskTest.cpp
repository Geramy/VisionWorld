#include "../Ownership/LandTown.hpp"

#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWServer/Chat/ChatDesk.hpp>

namespace vw::server {
namespace {

using packets::VWChatSendPacket;

/// Ann and Bob stand together, Cat is too far away to read them.
class ChatDeskTest : public LandTown {
protected:
    using Desk = ChatDesk<land::MemoryMailStore>;

    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
        }
        stand(kCat, moved_by(kSpawn, {rules_of_chat_.nearby_metres + 1.0F, 0, 0}));
        now_ += std::chrono::hours{1};
    }

    packets::VWChatAnswerPacket say(PeerId peer, const std::string& text = "Hello") {
        chat_->hear(transport_, *sessions_.find(peer), VWChatSendPacket{1, chat::Nearby{}, text},
                    sessions_, desk_->books().people, now_);
        return transport_.heard[peer].chat_answers.back();
    }
    [[nodiscard]] std::vector<std::string> texts(PeerId peer) {
        chat_->step(transport_, sessions_, desk_->books().people, now_);
        std::vector<std::string> all;
        for (const auto& message : transport_.heard[peer].messages) {
            all.push_back(message.text);
        }
        return all;
    }

    ChatRules rules_of_chat_;
    std::shared_ptr<land::MemoryMailStore> mail_ = std::make_shared<land::MemoryMailStore>();
    std::unique_ptr<Desk> chat_ = std::make_unique<Desk>(mail_, rules_of_chat_);
};

TEST_F(ChatDeskTest, ThoseNearbyReadItWithTheNameTheServerKnows) {
    const auto answer = say(kAnn);
    EXPECT_FALSE(answer.refusal());
    ASSERT_EQ(texts(kBob).size(), 1U);
    const auto message = heard(kBob).messages.front();
    EXPECT_EQ(message.id, answer.message());
    EXPECT_EQ(message.from, person(kAnn));
    EXPECT_EQ(message.name, "Peer");
    EXPECT_EQ(message.sent_at_ms, answer.sent_at_ms());
    EXPECT_EQ(message.audience, chat::Audience{chat::Nearby{}});
    EXPECT_TRUE(texts(kAnn).empty()) << "the answer is enough";
    EXPECT_TRUE(texts(kCat).empty());
}

TEST_F(ChatDeskTest, ABlockHidesBothWaysAndLooksLikeNothing) {
    ASSERT_TRUE(desk_->books().people.blocks().size() == 0);
    ASSERT_FALSE(ask(kAnn, land::BlockPerson{person(kBob), "Bob"}).refusal());
    const auto from_bob = say(kBob, "to Ann");
    EXPECT_FALSE(from_bob.refusal());
    EXPECT_NE(from_bob.message(), MessageId{});
    EXPECT_FALSE(say(kAnn, "to Bob").refusal());
    EXPECT_TRUE(texts(kAnn).empty());
    EXPECT_TRUE(texts(kBob).empty());
}

TEST_F(ChatDeskTest, GuestsReadAndDoNotWrite) {
    constexpr PeerId kGuest{9};
    ASSERT_TRUE(enter(kGuest, std::nullopt, DeviceKey{9}));
    EXPECT_EQ(say(kGuest).refusal(), chat::Refusal::GuestsOnlyRead);
    EXPECT_FALSE(say(kAnn).refusal());
    EXPECT_EQ(texts(kGuest).size(), 1U);
}

TEST_F(ChatDeskTest, NobodyWritesMoreThanOthersCanRead) {
    for (std::size_t i = 0; i < rules_of_chat_.messages_in_a_row; ++i) {
        EXPECT_FALSE(say(kAnn).refusal());
    }
    EXPECT_EQ(say(kAnn).refusal(), chat::Refusal::TooOften);
    EXPECT_FALSE(say(kBob).refusal()) << "others can";
    now_ += rules_of_chat_.time_per_message;
    EXPECT_FALSE(say(kAnn).refusal());
    std::size_t sent = 0;
    for (int second = 0; second < 3'600; ++second) {
        now_ += std::chrono::seconds{1};
        sent += say(kAnn).refusal() ? 0 : 1;
    }
    EXPECT_LE(sent, 600 + rules_of_chat_.messages_for_a_while);
}

TEST_F(ChatDeskTest, ManyMessagesWaitForLaterSteps) {
    rules_of_chat_.copies_per_step = 2;
    rules_of_chat_.most_waiting_copies = 3;
    chat_ = std::make_unique<Desk>(mail_, rules_of_chat_);
    for (int i = 0; i < 4; ++i) {
        EXPECT_FALSE(say(kAnn, std::to_string(i)).refusal() && i < 3);
    }
    EXPECT_EQ(texts(kBob), (std::vector<std::string>{"0", "1"}));
    EXPECT_EQ(texts(kBob), (std::vector<std::string>{"0", "1", "2"})) << "the last was refused";
}

}  // namespace
}  // namespace vw::server
