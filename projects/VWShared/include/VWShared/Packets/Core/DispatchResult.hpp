#pragma once

#include <cstdint>

namespace vw::packets {

enum class DispatchResult : std::uint8_t {
    Handled,
    Empty,         ///< No bytes at all.
    Unknown,       ///< An id this side does not accept.
    WrongChannel,  ///< A known id that arrived on the wrong channel.
    Malformed,     ///< The payload did not parse.
};

}  // namespace vw::packets
