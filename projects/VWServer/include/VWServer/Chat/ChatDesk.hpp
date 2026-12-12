#pragma once

#include <VWServer/Chat/ChatLimit.hpp>
#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Chat/NearbyChat.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

namespace vw::server {

/// Takes what players write to each other, and decides who reads it. The text never goes
/// into a log.
class ChatDesk {
public:
    explicit ChatDesk(const ChatRules& rules) : limit_(rules), nearby_(rules) {}

    [[nodiscard]] packets::VWChatAnswerPacket hear(const PlayerSession& from,
                                                   const packets::VWChatSendPacket& packet,
                                                   const SessionTable& sessions,
                                                   const land::People& people, TimePoint now);

    /// One step of the world.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport) {
        nearby_.step(transport);
    }

private:
    ChatLimit limit_;
    NearbyChat nearby_;
};

}  // namespace vw::server
