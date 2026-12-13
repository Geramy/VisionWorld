#include <VWServer/Chat/NewMessage.hpp>

#include <stdlib.h>

#include <chrono>

namespace vw::server {
MessageId NewMessage::random_id() {
    std::uint64_t id = 0;
    while (id == 0) {
        arc4random_buf(&id, sizeof(id));
    }
    return MessageId{id};
}

std::int64_t NewMessage::milliseconds_now() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}

chat::Message NewMessage::from(const PlayerSession& writer,
                               const packets::VWChatSendPacket& packet) {
    return {.id = random_id(),
            .audience = packet.audience(),
            .from = writer.person(),
            .name = writer.display_name(),
            .sent_at_ms = milliseconds_now(),
            .text = packet.text()};
}

}  // namespace vw::server
