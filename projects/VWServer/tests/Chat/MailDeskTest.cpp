#include "../Ownership/LandTown.hpp"

#include <VWLand/Mail/MemoryMailStore.hpp>
#include <VWServer/Chat/ChatDesk.hpp>

#include <algorithm>

namespace vw::server {
namespace {

using chat::Refusal;
using packets::VWChatSendPacket;

/// Ann and Bob are friends. Cat is in a group with both.
class MailDeskTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob, kCat}) {
            ASSERT_TRUE(enter(peer));
        }
        ask(kAnn, land::AskFriend{person(kBob)});
        ask(kBob, land::AskFriend{person(kAnn)});
        group_ = GroupId{ask(kAnn, land::FoundGroup{"Walkers"}).made()};
        for (const auto peer : {kBob, kCat}) {
            ASSERT_FALSE(ask(kAnn, land::InvitePerson{group_, person(peer)}).refusal());
            ASSERT_FALSE(ask(peer, land::JoinGroup{group_}).refusal());
        }
        open_mail();
    }

    void open_mail() {
        chat_ = std::make_unique<ChatDesk<land::MemoryMailStore>>(mail_, rules_of_chat_);
        carry();
    }
    void carry() {
        for (int i = 0; i < 2; ++i) {
            chat_->step(transport_, sessions_, desk_->books().people, now_);
            ASSERT_TRUE(chat_->finish(std::chrono::seconds{10}));
        }
        chat_->step(transport_, sessions_, desk_->books().people, now_);
    }

    std::optional<Refusal> say(PeerId peer, const chat::Audience& audience,
                               const std::string& text = "Hello") {
        now_ += std::chrono::minutes{1};
        chat_->hear(transport_, *sessions_.find(peer), VWChatSendPacket{1, audience, text},
                    sessions_, desk_->books().people, now_);
        carry();
        return transport_.heard[peer].chat_answers.back().refusal();
    }
    void leave(PeerId peer) {
        chat_->left(peer);
        sessions_.leave(peer);
        transport_.heard[peer] = {};
    }
    void come_back(PeerId peer) {
        ASSERT_TRUE(enter(peer));
        carry();
    }
    [[nodiscard]] std::vector<std::string> texts(PeerId peer) {
        std::vector<std::string> all;
        for (const auto& message : heard(peer).messages) {
            all.push_back(message.text);
        }
        return all;
    }

    using Texts = std::vector<std::string>;

    GroupId group_{};
    ChatRules rules_of_chat_;
    std::shared_ptr<land::MemoryMailStore> mail_ = std::make_shared<land::MemoryMailStore>();
    std::unique_ptr<ChatDesk<land::MemoryMailStore>> chat_;
};

TEST_F(MailDeskTest, OnlyTheFriendReadsIt) {
    EXPECT_EQ(say(kAnn, person(kBob), "for Bob"), std::nullopt);
    EXPECT_EQ(texts(kBob), Texts{"for Bob"});
    const auto& message = heard(kBob).messages.front();
    EXPECT_EQ(message.audience, chat::Audience{person(kAnn)}) << "whose conversation it is";
    EXPECT_EQ(message.name, "Peer");
    EXPECT_EQ(message.id, heard(kAnn).chat_answers.back().message());
    EXPECT_TRUE(texts(kAnn).empty());
    EXPECT_TRUE(texts(kCat).empty());
    EXPECT_EQ(say(kCat, person(kBob)), Refusal::NotFriends);
}

TEST_F(MailDeskTest, ItWaitsForSomeoneWhoIsAwayAndThroughARestart) {
    leave(kBob);
    EXPECT_EQ(say(kAnn, person(kBob), "1"), std::nullopt);
    EXPECT_EQ(say(kAnn, person(kBob), "2"), std::nullopt);
    open_mail();
    come_back(kBob);
    EXPECT_EQ(texts(kBob), (Texts{"1", "2"}));

    chat_->hear(*sessions_.find(kBob), packets::VWChatReadPacket{heard(kBob).messages[0].id});
    carry();
    leave(kBob);
    come_back(kBob);
    EXPECT_EQ(texts(kBob), Texts{"2"}) << "until it is read it comes again";
}

TEST_F(MailDeskTest, NobodyCanRemoveWhatTheyDidNotGet) {
    leave(kBob);
    EXPECT_EQ(say(kAnn, person(kBob)), std::nullopt);
    chat_->hear(*sessions_.find(kCat),
                packets::VWChatReadPacket{heard(kAnn).chat_answers.back().message()});
    come_back(kBob);
    EXPECT_EQ(texts(kBob).size(), 1U);
}

TEST_F(MailDeskTest, EveryoneInTheGroupReadsItAndNobodyElse) {
    EXPECT_EQ(say(kAnn, group_, "all"), std::nullopt);
    EXPECT_EQ(texts(kBob), Texts{"all"});
    EXPECT_EQ(texts(kCat), Texts{"all"});
    EXPECT_EQ(heard(kCat).messages.front().audience, chat::Audience{group_});
    ASSERT_FALSE(ask(kCat, land::RemoveMember{group_, person(kCat)}).refusal());
    EXPECT_EQ(say(kCat, group_), Refusal::NotInGroup);
    EXPECT_EQ(say(kAnn, group_, "without Cat"), std::nullopt);
    EXPECT_EQ(texts(kCat), Texts{"all"});
    EXPECT_EQ(say(kAnn, GroupId{999}), Refusal::NotInGroup);
}

TEST_F(MailDeskTest, ABlockLooksLikeAFriendshipThatEnded) {
    leave(kBob);
    EXPECT_EQ(say(kAnn, person(kBob), "before"), std::nullopt);
    come_back(kBob);
    transport_.heard[kBob] = {};
    ASSERT_FALSE(ask(kBob, land::BlockPerson{person(kAnn), "Ann"}).refusal());
    EXPECT_EQ(say(kAnn, person(kBob)), Refusal::NotFriends);
    EXPECT_EQ(say(kAnn, group_, "to all"), std::nullopt);
    EXPECT_EQ(say(kBob, group_, "from Bob"), std::nullopt);
    EXPECT_TRUE(texts(kBob).empty());
    EXPECT_TRUE(texts(kAnn).empty());
    EXPECT_EQ(texts(kCat), (Texts{"to all", "from Bob"}));
    leave(kBob);
    come_back(kBob);
    EXPECT_TRUE(texts(kBob).empty()) << "nor does what waited since before";
}

TEST_F(MailDeskTest, TheWriterHearsOfAMessageThatNobodyRead) {
    leave(kBob);
    EXPECT_EQ(say(kAnn, person(kBob)), std::nullopt);
    const auto id = heard(kAnn).chat_answers.back().message();
    leave(kAnn);
    const auto now = heard(kAnn).chat_answers.size();
    EXPECT_EQ(now, 0U);
    mail_->expire(std::numeric_limits<std::int64_t>::max() - 1,
                  std::numeric_limits<std::int64_t>::max());
    come_back(kAnn);
    ASSERT_EQ(heard(kAnn).lost.size(), 1U);
    EXPECT_EQ(heard(kAnn).lost.front().message(), id);
    EXPECT_EQ(heard(kAnn).lost.front().audience(), chat::Audience{person(kBob)});
    come_back(kBob);
    EXPECT_TRUE(texts(kBob).empty());
}

TEST_F(MailDeskTest, InALargeGroupOnlyThoseInTheWorldReadIt) {
    rules_of_chat_.largest_group_with_mail = 1;
    open_mail();
    leave(kCat);
    EXPECT_EQ(say(kAnn, group_), std::nullopt);
    EXPECT_EQ(texts(kBob).size(), 1U);
    come_back(kCat);
    EXPECT_TRUE(texts(kCat).empty());
}

}  // namespace
}  // namespace vw::server
