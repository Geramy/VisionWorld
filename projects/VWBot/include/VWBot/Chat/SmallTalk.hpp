#pragma once

#include <VWClientCore/Chat/ChatDraft.hpp>
#include <VWShared/Chat/Message.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace vw::bot {

/// Answers now and then when someone nearby writes something. Of several bots only the one
/// closest to them does.
class SmallTalk {
public:
    static constexpr std::chrono::seconds kPause{8};

    /// Without a while it never answers.
    explicit SmallTalk(std::chrono::seconds after = {}) : after_(after) {}

    /// Call it after the client has received.
    template <typename Client>
    void run(Client& client, TimePoint now) {
        if (after_ == std::chrono::seconds{}) {
            return;
        }
        for (const auto& message : client.known().chat.take_messages()) {
            if (!answer_at_ && now >= quiet_until_ && is_for(client, message)) {
                answer_at_ = now + after_;
            }
        }
        if (answer_at_ && now >= *answer_at_) {
            client.ask(client::ChatDraft{chat::Nearby{}, std::string{phrase(said_++)}});
            answer_at_.reset();
            quiet_until_ = now + kPause;
        }
        // Nobody here reads the answers of the server.
        static_cast<void>(client.known().chat.take_answers());
    }

    /// What a bot says, in turn.
    [[nodiscard]] static std::string_view phrase(std::size_t number);

private:
    /// Two bots would otherwise answer each other for ever.
    [[nodiscard]] static bool is_phrase(std::string_view text);

    template <typename Client>
    [[nodiscard]] static bool is_for(const Client& client, const chat::Message& message) {
        if (!std::holds_alternative<chat::Nearby>(message.audience) || is_phrase(message.text)) {
            return false;
        }
        const auto& others = client.others().in_view();
        const auto speaker = std::ranges::find_if(others, [&](const auto& other) {
            return client.known().land.person_of(other.first) == message.from;
        });
        if (speaker == others.end()) {
            return false;
        }
        const auto metres_to = [&](const wire::WorldPosition& place) {
            return length(offset_between(speaker->second.position(), place));
        };
        const auto own_metres = metres_to(client.own()->position());
        return std::ranges::none_of(others, [&](const auto& other) {
            // Guests cannot write.
            return other.first != speaker->first && client.known().land.person_of(other.first) &&
                   metres_to(other.second.position()) < own_metres;
        });
    }

    std::chrono::seconds after_;
    std::optional<TimePoint> answer_at_;
    TimePoint quiet_until_{};
    std::size_t said_ = 0;
};

}  // namespace vw::bot
