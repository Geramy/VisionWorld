#include <VWServer/Chat/ChatDesk.hpp>

#include <stdlib.h>

#include <chrono>
#include <variant>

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

std::int64_t milliseconds_since_1970() {
    const auto time = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(time).count();
}

}  // namespace

packets::VWChatAnswerPacket ChatDesk::hear(const PlayerSession& from,
                                           const packets::VWChatSendPacket& packet,
                                           const SessionTable& sessions,
                                           const land::People& people, TimePoint now) {
    const auto refuse = [&](chat::Refusal why) {
        return packets::VWChatAnswerPacket::refused(packet.request(), why);
    };
    if (from.person() == PersonId{}) {
        return refuse(chat::Refusal::GuestsOnlyRead);
    }
    if (!limit_.allows(from.person(), now)) {
        return refuse(chat::Refusal::TooOften);
    }
    if (!std::holds_alternative<chat::Nearby>(packet.audience())) {
        return refuse(chat::Refusal::NotFriends);
    }
    const chat::Message message{.id = random_id(),
                                .audience = packet.audience(),
                                .from = from.person(),
                                .name = from.display_name(),
                                .sent_at_ms = milliseconds_since_1970(),
                                .text = packet.text()};
    if (!nearby_.say(message, from, sessions, people)) {
        return refuse(chat::Refusal::Busy);
    }
    return packets::VWChatAnswerPacket::sent(packet.request(), message.id, message.sent_at_ms);
}

}  // namespace vw::server
