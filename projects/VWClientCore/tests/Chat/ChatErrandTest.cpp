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
                     packets::VWWelcomePacket{PlayerId{5}, 30, {0, 0, wire::Vec3{512, 0, 512}},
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
    std::unique_ptr<ChatErrand> errand_ = std::make_unique<ChatErrand>(link_);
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
    errand_ = std::make_unique<ChatErrand>(link_);
    pass();
    EXPECT_EQ(said_.size(), 1U);
    ASSERT_EQ(lines().size(), 2U) << "the conversation outlives a visit";
    EXPECT_EQ(lines()[0].refusal, chat::Refusal::Busy);
    EXPECT_EQ(lines()[1].refusal, chat::Refusal::Busy);
}

}  // namespace
}  // namespace vw::client
