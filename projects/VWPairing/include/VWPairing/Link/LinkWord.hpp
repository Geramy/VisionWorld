#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <optional>

namespace vw::pairing {

/// All that two paired devices say to each other, one byte each. Whoever hears anything else
/// ends the connection. There is no word that carries a key, a recovery code or who somebody
/// is, and none by which a phone changes anything in the world.
enum class LinkWord : std::uint8_t {
    /// The phone's first, which shows that it is there now.
    Here = 1,
    /// Whoever says it has deleted the pair, and the other does the same.
    Removed = 2
};

[[nodiscard]] inline std::optional<LinkWord> read_word(View message) {
    if (message.size() != 1 || (message[0] != static_cast<std::uint8_t>(LinkWord::Here) &&
                                message[0] != static_cast<std::uint8_t>(LinkWord::Removed))) {
        return std::nullopt;
    }
    return static_cast<LinkWord>(message[0]);
}

}  // namespace vw::pairing
