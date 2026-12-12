#pragma once

#include <cstdint>

namespace vw::chat {

/// Why a message was not sent. Values are part of the protocol: add new ones at the end.
enum class Refusal : std::uint8_t {
    /// Guests only read, as nobody could block or report them.
    GuestsOnlyRead,
    TooOften,
    /// Also for someone who blocked the one who writes.
    NotFriends,
    NotInGroup,
    /// The server has too much to do. Try again later.
    Busy,
    /// Too many messages wait for this friend already.
    Full,
};

}  // namespace vw::chat
