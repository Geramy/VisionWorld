#pragma once

#include <VWBot/Story/Storyteller.hpp>
#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWShared/Chat/Message.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::bot {

/// What Ann and Bob write to each other. Both must have entered the world and stand where
/// they arrived.
template <typename Transport>
class ChatStory {
public:
    using Client = client::WorldClient<Transport>;

    ChatStory(Client& ann, Client& bob, typename Storyteller<Transport>::LetTimePass let_time_pass)
        : ann_(ann), bob_(bob), story_(std::move(let_time_pass)) {}

    /// They can read each other, and nobody can write without end. Returns what went wrong.
    [[nodiscard]] std::vector<std::string> talk() {
        const auto question = say(ann_, chat::Nearby{}, "How are you?");
        expect_arrives(bob_, question, "How are you?", "Ann");
        const auto answer = say(bob_, chat::Nearby{}, "Fine!\n❤️");
        expect_arrives(ann_, answer, "Fine!\n❤️", "Bob");

        std::size_t refused = 0;
        for (int i = 0; i < 12; ++i) {
            const auto sent = say(ann_, chat::Nearby{}, std::to_string(i));
            refused += sent && sent->refusal() == chat::Refusal::TooOften ? 1 : 0;
        }
        if (refused == 0) {
            story_.complain("Ann could write without end");
        }
        return story_.take_problems();
    }

    /// The same after one of them has blocked the other: the server takes the messages,
    /// and they do not arrive.
    [[nodiscard]] std::vector<std::string> talk_parted() {
        take_messages();
        for (auto* who : {&ann_, &bob_}) {
            const auto sent = say(*who, chat::Nearby{}, "Do you hear me?");
            if (!sent || sent->refusal()) {
                story_.complain("it can be seen that a message does not arrive");
            }
        }
        for (auto waited = std::chrono::milliseconds{}; waited < std::chrono::seconds{2};) {
            waited += story_.let_time_pass();
        }
        if (take_messages() != 0) {
            story_.complain("someone reads a person they are parted from");
        }
        return story_.take_problems();
    }

private:
    using Answer = std::optional<packets::VWChatAnswerPacket>;

    /// Empty when the server says nothing, which is written down.
    Answer say(Client& who, const chat::Audience& audience, const std::string& text) {
        const auto request = who.ask(client::ChatDraft{audience, text});
        Answer answer;
        story_.expect("a message is answered", [&] {
            for (const auto& one : who.known().chat.take_answers()) {
                if (one.request() == request) {
                    answer = one;
                }
            }
            return answer.has_value();
        });
        return answer;
    }

    void expect_arrives(Client& reader, const Answer& sent, const std::string& text,
                        const std::string& name) {
        story_.expect("a message arrives", [&] {
            return std::ranges::any_of(
                reader.known().chat.take_messages(), [&](const chat::Message& message) {
                    return sent && message.id == sent->message() && message.text == text &&
                           message.name == name && message.sent_at_ms == sent->sent_at_ms();
                });
        });
    }

    std::size_t take_messages() {
        return ann_.known().chat.take_messages().size() + bob_.known().chat.take_messages().size();
    }

    Client& ann_;
    Client& bob_;
    Storyteller<Transport> story_;
};

}  // namespace vw::bot
