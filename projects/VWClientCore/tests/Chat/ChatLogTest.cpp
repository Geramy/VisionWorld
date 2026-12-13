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

TEST(ChatLogTest, KnowsTheTextWithoutRudeWords) {
    ChatLog log;
    auto rude = message(1, Nearby{}, kAnn);
    rude.text = "You bitch";
    log.take(rude);
    const auto line = log.lines(Nearby{}).front();
    EXPECT_EQ(line.text, "You bitch");
    EXPECT_EQ(line.covered, "You •••••");
}

TEST(ChatLogTest, CountsWhatWasNotRead) {
    ChatLog log;
    log.take(message(1, Nearby{}, kAnn));
    log.take(message(2, kAnn, kAnn));
    log.take(message(2, kAnn, kAnn));
    EXPECT_EQ(log.unread(kAnn), 1U) << "the same message again is none";
    EXPECT_EQ(log.unread(Nearby{}), 1U);
    EXPECT_EQ(log.unread(), 1U) << "those nearby may write all day";
    log.write(1, kAnn, "Hello");
    EXPECT_EQ(log.unread(kAnn), 1U) << "nor is one's own";
    log.read(kAnn);
    EXPECT_EQ(log.unread(kAnn), 0U);
    EXPECT_EQ(log.unread(), 0U);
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

TEST(ChatLogTest, TellsTheServerWhatWasReadButNotWhatWasSaidNearby) {
    ChatLog log;
    log.take(message(1, Nearby{}, kAnn));
    log.take(message(2, kAnn, kAnn));
    log.take(message(3, kAnn, kAnn));
    EXPECT_TRUE(log.take_read().empty());
    log.read(Nearby{});
    log.read(kAnn);
    EXPECT_EQ(log.take_read(), (std::vector{MessageId{2}, MessageId{3}}));
    EXPECT_TRUE(log.take_read().empty());
    log.take(message(3, kAnn, kAnn));
    EXPECT_EQ(log.take_read(), std::vector{MessageId{3}}) << "the server had not heard it";
    EXPECT_EQ(log.lines(kAnn).size(), 2U);
    EXPECT_EQ(log.unread(), 0U);
}

TEST(ChatLogTest, WhatMutedPeopleWriteDoesNotWait) {
    ChatLog log;
    log.mute({kBob});
    log.take(message(1, GroupId{1}, kBob));
    log.take(message(2, Nearby{}, kBob));
    EXPECT_EQ(log.take_read(), std::vector{MessageId{1}});
}

TEST(ChatLogTest, ShowsWhichMessageNobodyRead) {
    ChatLog log;
    log.write(1, kBob, "Where are you?");
    log.answered(1, packets::VWChatAnswerPacket::sent(1, MessageId{7}, 5));
    log.take(packets::VWChatLostPacket{MessageId{7}, kBob, 5});
    log.take(packets::VWChatLostPacket{MessageId{8}, kBob, 6});
    const auto lines = log.lines(kBob);
    ASSERT_EQ(lines.size(), 2U);
    EXPECT_TRUE(lines[0].is_lost);
    EXPECT_EQ(lines[0].text, "Where are you?");
    EXPECT_TRUE(lines[1].is_lost) << "also from before the app was started";
    EXPECT_EQ(lines[1].sent_at_ms, 6);
    EXPECT_EQ(log.take_read(), (std::vector{MessageId{7}, MessageId{8}}));
}

TEST(ChatLogTest, AReportTakesOnlyTheLastMessagesOfThatPerson) {
    ChatLog log;
    for (std::uint64_t id = 1; id <= 12; ++id) {
        auto sent = message(id, Nearby{}, kBob);
        sent.seal = {id, id};
        log.take(sent);
    }
    log.take(message(13, Nearby{}, kAnn));
    log.take(message(14, kBob, kBob));
    const auto report = log.report_about(kBob, Nearby{}, chat::ReportReason::Threats);
    EXPECT_EQ(report.person, kBob);
    EXPECT_EQ(report.reason, chat::ReportReason::Threats);
    ASSERT_EQ(report.messages.size(), chat::Report::kMostMessages);
    auto last = message(12, Nearby{}, kBob);
    last.seal = {12, 12};
    EXPECT_EQ(report.messages.back(), last) << "as it came, or its seal is worth nothing";
    EXPECT_EQ(report.messages.front().id, MessageId{3});
}

}  // namespace
}  // namespace vw::client
