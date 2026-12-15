#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <gtest/gtest.h>

#include <string>

namespace vw::packets {
namespace {

const auto kPlace = land::CityGrid{}.place(0, 0, {});

class RecordingHandler {
public:
    void operator()(const VWHelloPacket& packet) { seen = "hello " + packet.display_name(); }
    void operator()(const VWLeavePacket&) { seen = "leave"; }
    void operator()(const VWCompanionRequestPacket&) { seen = "companion"; }
    void operator()(const VWPersonProofPacket&) { seen = "proof"; }
    void operator()(const VWLandOverviewRequestPacket&) { seen = "overview"; }
    void operator()(const VWPosePacket&) { seen = "pose"; }
    void operator()(const VWTravelRequestPacket&) { seen = "travel"; }
    void operator()(const VWLandRequestPacket&) { seen = "land"; }
    void operator()(const VWGroupRequestPacket&) { seen = "group"; }
    void operator()(const VWChatSendPacket&) { seen = "chat"; }
    void operator()(const VWChatReadPacket&) { seen = "read"; }
    void operator()(const VWChatReportPacket&) { seen = "report"; }
    void operator()(const VWFriendRequestPacket&) { seen = "friend"; }
    void operator()(const VWLookRequestPacket&) { seen = "look"; }
    void operator()(const VWLandQuestionPacket&) { seen = "question"; }
    void operator()(const VWLandAccessQuestionPacket&) { seen = "access"; }
    void operator()(const VWInventoryRequestPacket&) { seen = "inventory"; }
    void operator()(const VWInventoryLookPacket&) { seen = "look"; }
    void operator()(const VWInventoryReadPacket&) { seen = "read"; }
    void operator()(const VWCityUsesQuestionPacket&) { seen = "uses"; }
    void operator()(const VWVoiceStatePacket&) { seen = "voice"; }
    void operator()(const VWPassOnPacket&) { seen = "pass on"; }
    void operator()(const VWThingRequestPacket&) { seen = "thing"; }
    void operator()(const VWScriptRequestPacket&) { seen = "script"; }
    void operator()(const VWThingClickPacket&) { seen = "click"; }
    void operator()(const VWLooseGripPacket&) { seen = "grip"; }
    void operator()(const VWLooseHandsPacket&) { seen = "hands"; }
    void operator()(const VWFileOfferPacket&) { seen = "offer"; }
    void operator()(const VWFilePiecePacket&) { seen = "piece"; }
    void operator()(const VWFileQuestionPacket&) { seen = "file"; }
    void operator()(const VWMovePacket& packet) { seen = "move " + std::to_string(packet.move().sequence()); }
    void operator()(const VWSecondJumpMovePacket& packet) {
        seen = "extra " + std::to_string(packet.move().sequence());
    }

    std::string seen;
};

class PacketDispatcherTest : public testing::Test {
protected:
    DispatchResult dispatch(Channel channel, const ByteBuffer& frame) {
        return ServerDispatcher::dispatch(channel, frame, handler_);
    }

    RecordingHandler handler_;
    const ByteBuffer hello_ = VWHelloPacket{1, "Ada"}.to_frame();
    const ByteBuffer move_ = VWMovePacket{wire::Move{9, 0, kPlace, {}, 0}}.to_frame();
};

TEST_F(PacketDispatcherTest, CallsTheHandlerForTheRightPacket) {
    EXPECT_EQ(dispatch(Channel::Reliable, hello_), DispatchResult::Handled);
    EXPECT_EQ(handler_.seen, "hello Ada");
    EXPECT_EQ(dispatch(Channel::Unreliable, move_), DispatchResult::Handled);
    EXPECT_EQ(handler_.seen, "move 9");
    EXPECT_EQ(dispatch(Channel::Reliable, VWCompanionRequestPacket{true}.to_frame()),
              DispatchResult::Handled);
    EXPECT_EQ(handler_.seen, "companion");
    const auto extra = VWSecondJumpMovePacket{wire::Move{10, 33, kPlace, {}, 0}, 100, 33}.to_frame();
    EXPECT_EQ(dispatch(Channel::Unreliable, extra), DispatchResult::Handled);
    EXPECT_EQ(handler_.seen, "extra 10");
}

TEST_F(PacketDispatcherTest, RejectsWithoutCallingTheHandler) {
    auto malformed = move_;
    malformed.pop_back();
    const auto welcome = VWWelcomePacket{PlayerId{1}, 30, kPlace}.to_frame();

    EXPECT_EQ(dispatch(Channel::Unreliable, {}), DispatchResult::Empty);
    EXPECT_EQ(dispatch(Channel::Reliable, {std::byte{200}}), DispatchResult::Unknown);
    EXPECT_EQ(dispatch(Channel::Reliable, welcome), DispatchResult::Unknown);
    EXPECT_EQ(dispatch(Channel::Reliable, move_), DispatchResult::WrongChannel);
    EXPECT_EQ(dispatch(Channel::Unreliable, malformed), DispatchResult::Malformed);
    EXPECT_EQ(handler_.seen, "");
}

}  // namespace
}  // namespace vw::packets
