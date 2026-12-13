#pragma once

#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

namespace vw::server {

/// Makes a message of what a player wrote. All but the text comes from the server.
struct NewMessage {
    [[nodiscard]] static chat::Message from(const PlayerSession& writer,
                                            const packets::VWChatSendPacket& packet);

    /// Nobody can guess one, so nobody can say anything about a message they did not get.
    [[nodiscard]] static MessageId random_id();
    /// Since 1970.
    [[nodiscard]] static std::int64_t milliseconds_now();
};

}  // namespace vw::server
