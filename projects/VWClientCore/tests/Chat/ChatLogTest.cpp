#include <VWClientCore/Chat/ChatLog.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using chat::Nearby;

constexpr PersonId kAnn{1};
constexpr PersonId kBob{2};

chat::Message message(std::uint64_t id, const chat::Audience& audience, PersonId from) {
    return {.id = MessageId{id}, .audience = audience, .from = from, .name = "Name",
            .sent_at_ms = 5, .text = std::to_string(id)};
}

TEST(ChatLogTest, KeepsConversationsApart) {
    ChatLog log;
    log.take(message(1, Nearby{}, kAnn));
    log.take(message(2, kAnn, kAnn));
    log.take(message(3, GroupId{1}, kAnn));
    log.take(message(4, Nearby{}, kBob));
    EXPECT_EQ(log.lines(Nearby{}).size(), 2U);
    EXPECT_EQ(log.lines(kAnn).size(), 1U);
    EXPECT_EQ(log.lines(kBob).size(), 0U);
    EXPECT_EQ(log.conversations(), (std::vector<chat::Audience>{Nearby{}, GroupId{1}, kAnn}));
}

TEST(ChatLogTest, CountsWhatWasNotRead) {
    ChatLog log;
    log.take(message(1, Nearby{}, kAnn));
    log.take(message(2, kAnn, kAnn));
    log.take(message(2, kAnn, kAnn));
    EXPECT_EQ(log.unread(), 2U) << "the same message again is none";
    log.write(1, kAnn, "Hello");
    EXPECT_EQ(log.unread(kAnn), 1U) << "nor is one's own";
    log.read(kAnn);
    EXPECT_EQ(log.unread(kAnn), 0U);
    EXPECT_EQ(log.unread(), 1U);
}

TEST(ChatLogTest, MutedPeopleAreOutOfSightUntilTheyAreNot) {
    ChatLog log;
    log.take(message(1, Nearby{}, kAnn));
    log.mute({kAnn});
    EXPECT_TRUE(log.lines(Nearby{}).empty());
    EXPECT_EQ(log.unread(), 0U);
    log.mute({});
    EXPECT_EQ(log.lines(Nearby{}).size(), 1U);
}

TEST(ChatLogTest, OnesOwnMessageLearnsWhatBecameOfIt) {
    ChatLog log;
    log.write(1, Nearby{}, "a");
    log.write(2, Nearby{}, "b");
    EXPECT_EQ(log.lines(Nearby{}).front().sent_at_ms, 0);
    log.answered(1, packets::VWChatAnswerPacket::sent(9, MessageId{7}, 1234));
    log.answered(2, packets::VWChatAnswerPacket::refused(10, chat::Refusal::TooOften));
    const auto lines = log.lines(Nearby{});
    EXPECT_EQ(lines[0].id, MessageId{7});
    EXPECT_EQ(lines[0].sent_at_ms, 1234);
    EXPECT_EQ(lines[0].from, std::nullopt);
    EXPECT_EQ(lines[1].refusal, chat::Refusal::TooOften);
}

TEST(ChatLogTest, ForgetsTheOldest) {
    ChatLog log;
    for (std::uint64_t id = 1; id <= ChatLog::kMostLines + 5; ++id) {
        log.take(message(id, Nearby{}, kAnn));
    }
    EXPECT_EQ(log.lines(Nearby{}).size(), ChatLog::kMostLines);
    EXPECT_EQ(log.lines(Nearby{}).front().id, MessageId{6});
}

}  // namespace
}  // namespace vw::client
