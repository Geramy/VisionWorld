#pragma once

#include <VWServer/Chat/ChatLimit.hpp>
#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Chat/MailDesk.hpp>
#include <VWServer/Chat/NearbyChat.hpp>
#include <VWServer/Chat/NewMessage.hpp>
#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Chat/VWChatAnswerPacket.hpp>
#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

#include <chrono>
#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace vw::server {

/// Takes what players write to each other, and decides who reads it. The text never goes
/// into a log.
template <typename MailStore>
class ChatDesk {
public:
    ChatDesk(std::shared_ptr<MailStore> store, const ChatRules& rules)
        : limit_(rules), nearby_(rules), mail_(std::move(store), rules) {}

    void left(PeerId peer) { mail_.left(peer); }

    template <typename Transport>
    void hear(net::ITransport<Transport>& transport, const PlayerSession& from,
              const packets::VWChatSendPacket& packet, const SessionTable& sessions,
              const land::People& people, TimePoint now) {
        const auto refuse = [&](chat::Refusal why) {
            transport.send(from.peer(),
                           packets::VWChatAnswerPacket::refused(packet.request(), why));
        };
        if (from.person() == PersonId{}) {
            return refuse(chat::Refusal::GuestsOnlyRead);
        }
        if (!limit_.allows(from.person(), now)) {
            return refuse(chat::Refusal::TooOften);
        }
        auto message = NewMessage::from(from, packet);
        if (!std::holds_alternative<chat::Nearby>(packet.audience())) {
            if (const auto refusal =
                    mail_.hear(from, packet.request(), std::move(message), sessions, people)) {
                refuse(*refusal);
            }
            return;
        }
        const auto answer = packets::VWChatAnswerPacket::sent(packet.request(), message.id,
                                                              message.sent_at_ms);
        if (!nearby_.say(std::move(message), from, sessions, people)) {
            return refuse(chat::Refusal::Busy);
        }
        transport.send(from.peer(), answer);
    }

    void hear(const PlayerSession& from, const packets::VWChatReadPacket& packet) {
        mail_.read(from, packet.message());
    }

    /// One step of the world.
    template <typename Transport>
    void step(net::ITransport<Transport>& transport, const SessionTable& sessions,
              const land::People& people) {
        nearby_.step(transport);
        mail_.step(transport, sessions, people);
    }

    /// Waits until all messages are stored. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) { return mail_.finish(timeout); }

private:
    ChatLimit limit_;
    NearbyChat nearby_;
    MailDesk<MailStore> mail_;
};

}  // namespace vw::server
