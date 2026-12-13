#pragma once

#include <VWClientCore/Chat/ChatLink.hpp>
#include <VWClientCore/Speech/Remark.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWShared/Packets/Chat/VWChatReadPacket.hpp>
#include <VWShared/Text/RudeWords.hpp>

#include <chrono>
#include <cstdint>
#include <map>
#include <set>
#include <variant>

namespace vw::client {

/// The network thread's end of a `ChatLink`, for one visit.
class ChatErrand {
public:
    /// What people nearby say also goes to `speech`. Both must outlive this. What was
    /// written while there was no connection is not sent: the player may be somewhere else
    /// by now.
    ChatErrand(ChatLink& link, RemarkBox& speech) : link_(link), speech_(speech) {
        for (const auto& outgoing : link_.take_waiting()) {
            fail(outgoing.number);
        }
        if (!link_.take_reports().empty()) {
            link_.reported(chat::Refusal::Busy);
        }
    }
    ChatErrand(const ChatErrand&) = delete;
    ChatErrand& operator=(const ChatErrand&) = delete;

    /// Nobody will answer any more.
    ~ChatErrand() {
        for (const auto& [request, draft] : sent_) {
            fail(draft);
        }
        if (!reported_.empty()) {
            link_.reported(chat::Refusal::Busy);
        }
    }

    /// Call it after the client has received.
    template <typename Transport>
    void run(WorldClient<Transport>& client) {
        if (!client.is_joined()) {
            return;
        }
        for (const auto& [number, draft] : link_.take_waiting()) {
            sent_.emplace(client.ask(draft), number);
        }
        for (const auto& report : link_.take_reports()) {
            reported_.insert(client.ask(report));
        }
        for (const auto& answer : client.known().chat.take_answers()) {
            if (const auto found = sent_.extract(answer.request())) {
                link_.with_log([&](ChatLog& log) { log.answered(found.mapped(), answer); });
            } else if (reported_.erase(answer.request()) != 0) {
                link_.reported(answer.refusal());
            }
        }
        for (const auto& message : client.known().chat.take_messages()) {
            const auto is_muted = link_.with_log([&](ChatLog& log) {
                log.take(message);
                return log.is_muted(message.from);
            });
            const auto speaker = client.known().land.player_of(message.from);
            if (!is_muted && speaker && std::holds_alternative<chat::Nearby>(message.audience)) {
                static_cast<void>(speech_.post(
                    {*speaker,
                     link_.covers_rude_words() ? RudeWords::covered(message.text) : message.text,
                     std::chrono::steady_clock::now()}));
            }
        }
        for (const auto& lost : client.known().chat.take_lost()) {
            link_.with_log([&](ChatLog& log) { log.take(lost); });
        }
        for (const auto message : link_.with_log([](ChatLog& log) { return log.take_read(); })) {
            client.tell(packets::VWChatReadPacket{message});
        }
    }

private:
    void fail(std::uint64_t draft) {
        link_.with_log([&](ChatLog& log) {
            log.answered(draft, packets::VWChatAnswerPacket::refused(0, chat::Refusal::Busy));
        });
    }

    ChatLink& link_;
    RemarkBox& speech_;
    /// The numbers of requests and of their drafts.
    std::map<std::uint32_t, std::uint64_t> sent_;
    std::set<std::uint32_t> reported_;
};

}  // namespace vw::client
