#include <VWServer/Chat/NewMessage.hpp>

#include <stdlib.h>

#include <chrono>

namespace vw::server {
namespace {

/// Nobody can guess one, so nobody can say anything about a message they did not get.
MessageId random_id() {
    std::uint64_t id = 0;
    while (id == 0) {
        arc4random_buf(&id, sizeof(id));
    }
    return MessageId{id};
}

}  // namespace

chat::Message NewMessage::from(const PlayerSession& writer,
                               const packets::VWChatSendPacket& packet) {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return {.id = random_id(),
            .audience = packet.audience(),
            .from = writer.person(),
            .name = writer.display_name(),
            .sent_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count(),
            .text = packet.text()};
}

}  // namespace vw::server
