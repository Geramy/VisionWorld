#pragma once

#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatLostPacket.hpp>
#include <VWShared/Packets/Chat/VWChatMessagePacket.hpp>
#include <VWShared/Packets/Chat/VWChatReportPacket.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

#include <cstdint>
#include <utility>
#include <vector>

namespace vw::client {

/// What the server sent of other people's messages, until someone takes it.
class ReceivedChat {
public:
    void operator()(const packets::VWChatMessagePacket& packet) {
        messages_.push_back(packet.message());
    }
    void operator()(const packets::VWChatAnswerPacket& packet) { answers_.push_back(packet); }
    void operator()(const packets::VWChatLostPacket& packet) { lost_.push_back(packet); }

    /// A packet that says something, with a number that the answer will have.
    [[nodiscard]] packets::VWChatSendPacket request_for(const ChatDraft& draft) {
        return {++request_count_, draft.audience, draft.text};
    }

    [[nodiscard]] packets::VWChatReportPacket request_for(const chat::Report& report) {
        return {++request_count_, report};
    }

    /// What came since the last call.
    [[nodiscard]] std::vector<chat::Message> take_messages() {
        return std::exchange(messages_, {});
    }
    [[nodiscard]] std::vector<packets::VWChatAnswerPacket> take_answers() {
        return std::exchange(answers_, {});
    }
    /// Messages of the player that nobody read in time.
    [[nodiscard]] std::vector<packets::VWChatLostPacket> take_lost() {
        return std::exchange(lost_, {});
    }

private:
    std::vector<chat::Message> messages_;
    std::vector<packets::VWChatAnswerPacket> answers_;
    std::vector<packets::VWChatLostPacket> lost_;
    std::uint32_t request_count_ = 0;
};

}  // namespace vw::client
