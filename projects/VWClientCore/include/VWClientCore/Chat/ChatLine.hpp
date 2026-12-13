#pragma once

#include <VWShared/Chat/Refusal.hpp>
#include <VWShared/Chat/Seal.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::client {

/// A message as the player sees it in a conversation.
struct ChatLine {
    [[nodiscard]] bool operator==(const ChatLine&) const = default;

    /// Different for each line of the app, and grows.
    std::uint64_t number = 0;
    /// No id until the server has taken it.
    MessageId id{};
    /// Empty for the player's own.
    std::optional<PersonId> from;
    std::string name;
    /// Milliseconds since 1970. 0 until the server has taken it.
    std::int64_t sent_at_ms = 0;
    std::string text;
    /// The text without rude words. Empty for the player's own.
    std::string covered;
    /// Proves to the server what someone wrote.
    chat::Seal seal{};
    /// Why the server did not take it.
    std::optional<chat::Refusal> refusal;
    /// It waited too long, and the friend never read it.
    bool is_lost = false;
};

}  // namespace vw::client
