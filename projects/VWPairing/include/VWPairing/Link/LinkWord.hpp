#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>

#include <cstdint>

namespace vw::pairing {

/// All that two paired devices say to each other: the first byte of every message. Whoever
/// hears anything else, or a word that is meant for the other side, ends the connection.
///
/// A phone can write into the text field that a page of the glasses offers to it, press the
/// button beside that field, and say something to people nearby. Nothing else in the world
/// obeys it: it opens no page, changes no setting, walks nowhere and chooses nothing. No word
/// carries a key, a recovery code or who somebody is.
enum class LinkWord : std::uint8_t {
    /// The phone's first, which shows that it is there now.
    Here = 1,
    /// Whoever says it has deleted the pair, and the other does the same.
    Removed = 2,

    /// From the phone; see PhoneWords.hpp.
    Open = 3,
    Type = 4,
    Submit = 5,
    Say = 6,

    /// From the glasses; see GlassesWords.hpp.
    Field = 16,
    NoField = 17,
    Said = 18
};

[[nodiscard]] inline bool is_word(View message, LinkWord word) {
    return !message.empty() && message[0] == static_cast<std::uint8_t>(word);
}

}  // namespace vw::pairing
