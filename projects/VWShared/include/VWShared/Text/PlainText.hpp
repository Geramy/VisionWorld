#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vw {

/// Text from a player that others will see. What is left of it cannot change how the text
/// around it looks, is never invisible, and is well-formed for a database.
class PlainText {
public:
    enum class Lines : std::uint8_t {
        /// Line breaks become spaces.
        One,
        /// At most one empty line in a row.
        Many,
    };

    /// Leaves out whatever is not allowed. May return nothing at all.
    [[nodiscard]] static std::string from(std::string_view text, Lines lines);

    /// The same, and never longer than `most_bytes`. Cuts no character in half.
    [[nodiscard]] static std::string shortened(std::string_view text, Lines lines,
                                               std::size_t most_bytes);

    /// For somebody who has not finished: spaces and empty lines stay as they typed them.
    /// Nothing when `text` is longer than `most_bytes`.
    [[nodiscard]] static std::optional<std::string> while_typing(std::string_view text, Lines lines,
                                                                 std::size_t most_bytes);

    /// How many characters `text` has, which must come from here.
    [[nodiscard]] static std::size_t length_of(std::string_view text);
};

}  // namespace vw
