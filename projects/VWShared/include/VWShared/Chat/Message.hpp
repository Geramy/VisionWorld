#pragma once

#include <VWShared/Chat/Audience.hpp>
#include <VWShared/Chat/Seal.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <string>

namespace vw::chat {

/// A message as someone receives it. All but the text comes from the server.
struct Message {
    [[nodiscard]] bool operator==(const Message&) const = default;

    MessageId id{};
    /// In a message from a friend it names that friend.
    Audience audience;
    PersonId from{};
    std::string name;
    /// Milliseconds since 1970.
    std::int64_t sent_at_ms = 0;
    std::string text;
    /// Empty until the server hands it to a reader.
    Seal seal{};
};

}  // namespace vw::chat
