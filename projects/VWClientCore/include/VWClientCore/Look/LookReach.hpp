#pragma once

#include <cstdint>

namespace vw::client {

/// Who sees the look that the player saved last.
enum class LookReach : std::uint8_t {
    /// There is no connection, or the server has not answered yet.
    OnlyHere,
    /// The server knows no account of theirs, so it keeps nothing.
    Guest,
    Everyone,
    /// The server does not want it.
    Refused,
    /// All of it but the painted skin, which the server does not take.
    WithoutSkin,
};

}  // namespace vw::client
