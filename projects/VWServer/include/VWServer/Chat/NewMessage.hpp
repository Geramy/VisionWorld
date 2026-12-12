#pragma once

#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

namespace vw::server {

/// Makes a message of what a player wrote. All but the text comes from the server.
struct NewMessage {
    [[nodiscard]] static chat::Message from(const PlayerSession& writer,
                                            const packets::VWChatSendPacket& packet);
};

}  // namespace vw::server
