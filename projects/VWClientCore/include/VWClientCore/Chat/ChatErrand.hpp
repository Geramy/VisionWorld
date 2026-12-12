#pragma once

#include <VWClientCore/Chat/ChatLink.hpp>
#include <VWClientCore/World/WorldClient.hpp>

#include <cstdint>
#include <map>

namespace vw::client {

/// The network thread's end of a `ChatLink`, for one visit.
class ChatErrand {
public:
    /// `link` must outlive this. What was written while there was no connection is not
    /// sent: the player may be somewhere else by now.
    explicit ChatErrand(ChatLink& link) : link_(link) {
        for (const auto& outgoing : link_.take_waiting()) {
            fail(outgoing.number);
        }
    }
    ChatErrand(const ChatErrand&) = delete;
    ChatErrand& operator=(const ChatErrand&) = delete;

    /// Nobody will answer any more.
    ~ChatErrand() {
        for (const auto& [request, draft] : sent_) {
            fail(draft);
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
        for (const auto& answer : client.known().chat.take_answers()) {
            if (const auto found = sent_.extract(answer.request())) {
                link_.with_log([&](ChatLog& log) { log.answered(found.mapped(), answer); });
            }
        }
        for (const auto& message : client.known().chat.take_messages()) {
            link_.with_log([&](ChatLog& log) { log.take(message); });
        }
    }

private:
    void fail(std::uint64_t draft) {
        link_.with_log([&](ChatLog& log) {
            log.answered(draft, packets::VWChatAnswerPacket::refused(0, chat::Refusal::Busy));
        });
    }

    ChatLink& link_;
    /// The numbers of requests and of their drafts.
    std::map<std::uint32_t, std::uint64_t> sent_;
};

}  // namespace vw::client
