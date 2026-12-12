#pragma once

#include <VWShared/Chat/Message.hpp>

namespace vw::land {

/// Something that waits for one person.
struct Mail {
    [[nodiscard]] bool operator==(const Mail&) const = default;

    /// For a notice, only the id, audience, sender and time of the lost message.
    chat::Message message;
    /// Tells the person that this message of theirs to a friend was never read.
    bool is_notice = false;
};

}  // namespace vw::land
