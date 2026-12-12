#pragma once

#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Presence/ArrivalLimit.hpp>
#include <VWShared/Core/Ids.hpp>

namespace vw::server {

/// Keeps one person from writing more than others can read, on however many headsets.
class ChatLimit {
public:
    explicit ChatLimit(const ChatRules& rules)
        : short_(rules.messages_in_a_row, rules.time_per_message),
          long_(rules.messages_for_a_while, rules.time_per_message_for_a_while) {}

    /// Counts a message. False when there were too many lately.
    [[nodiscard]] bool allows(PersonId person, TimePoint now);

private:
    ArrivalLimit short_;
    ArrivalLimit long_;
};

}  // namespace vw::server
