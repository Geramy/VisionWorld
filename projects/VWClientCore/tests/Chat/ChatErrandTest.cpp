#include "../World/Cities.hpp"

#include <VWClientCore/Chat/ChatErrand.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace vw::client {
namespace {

using chat::Nearby;

constexpr PeerId kServer{1000};
constexpr PeerId kAnnsHeadset{1};

class ChatErrandTest : public testing::Test {
protected:
    void SetUp() override {
        server_.send(kAnnsHeadset,
                     packets::VWWelcomePacket{PlayerId{5}, 30, kCities.place(0, 0, {512, 0, 512}),
                                              PersonId{1}});
        pass();
    }

    void pass() {
        static_cast<void>(visit_.receive());
        visit_.run(*errand_);
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.text(); }) {
                    said_.push_back(packet);
                }
            });
        });
    }
    std::vector<ChatLine> lines() {
        return link_.with_log([](ChatLog& log) { return log.lines(Nearby{}); });
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kAnnsHeadset);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ann"};
    ChatLink link_;
    RemarkBox speech_;
    std::unique_ptr<ChatErrand> errand_ = std::make_unique<ChatErrand>(link_, speech_);
    std::vector<packets::VWChatSendPacket> said_;
};

TEST_F(ChatErrandTest, SendsWhatThePlayerWroteAndBringsWhatOthersWrote) {
    EXPECT_TRUE(link_.write(Nearby{}, " Hello\u202E there "));
    pass();
    ASSERT_EQ(said_.size(), 1U);
    EXPECT_EQ(said_.front().text(), "Hello there");
    server_.send(kAnnsHeadset,
                 packets::VWChatAnswerPacket::sent(said_.front().request(), MessageId{3}, 77));
    server_.send(kAnnsHeadset, packets::VWChatMessagePacket{{.id = MessageId{4},
                                                             .audience = Nearby{},
                                                             .from = PersonId{2},
                                                             .name = "Bob",
                                                             .sent_at_ms = 78,
                                                             .text = "Hi"}});
    pass();
    ASSERT_EQ(lines().size(), 2U);
    EXPECT_EQ(lines()[0].sent_at_ms, 77);
    EXPECT_EQ(lines()[1].text, "Hi");
}

TEST_F(ChatErrandTest, HangsAboveHeadsOnlyWhatIsSaidNearby) {
    constexpr PersonId kBob{2};
    const auto say = [&](std::uint64_t id, const chat::Audience& audience, PersonId from,
                         const std::string& text = "Hi") {
        server_.send(kAnnsHeadset, packets::VWChatMessagePacket{{.id = MessageId{id},
                                                                 .audience = audience,
                                                                 .from = from,
                                                                 .name = "Bob",
                                                                 .sent_at_ms = 78,
                                                                 .text = text}});
        pass();
        return speech_.take();
    };
    server_.send(kAnnsHeadset, packets::VWPlayerJoinedPacket{PlayerId{6}, "Bob", kBob});
    const auto remark = say(1, Nearby{}, kBob);
    ASSERT_TRUE(remark);
    EXPECT_EQ(remark->speaker, PlayerId{6});
    EXPECT_EQ(remark->text, "Hi");
    EXPECT_FALSE(say(2, kBob, kBob)) << "only for this player";
    EXPECT_FALSE(say(3, GroupId{1}, kBob)) << "only for a group";
    EXPECT_FALSE(say(4, Nearby{}, PersonId{3})) << "out of sight";
    EXPECT_EQ(say(6, Nearby{}, kBob, "You bitch")->text, "You •••••");
    link_.cover_rude_words(false);
    EXPECT_EQ(say(7, Nearby{}, kBob, "You bitch")->text, "You bitch");
    link_.with_log([&](ChatLog& log) { log.mute({kBob}); });
    EXPECT_FALSE(say(5, Nearby{}, kBob));
}

TEST_F(ChatErrandTest, TakesNoTextThatCannotBeSent) {
    EXPECT_FALSE(link_.write(Nearby{}, " \n\u200B"));
    EXPECT_FALSE(link_.write(Nearby{}, std::string(chat::MessageText::kMostCharacters + 1, 'a')));
    EXPECT_TRUE(lines().empty());
}

TEST_F(ChatErrandTest, SaysWhatWasLostWithTheConnection) {
    link_.write(Nearby{}, "on its way");
    pass();
    errand_.reset();
    link_.write(Nearby{}, "too late");
    errand_ = std::make_unique<ChatErrand>(link_, speech_);
    pass();
    EXPECT_EQ(said_.size(), 1U);
    ASSERT_EQ(lines().size(), 2U) << "the conversation outlives a visit";
    EXPECT_EQ(lines()[0].refusal, chat::Refusal::Busy);
    EXPECT_EQ(lines()[1].refusal, chat::Refusal::Busy);
}

}  // namespace
}  // namespace vw::client
