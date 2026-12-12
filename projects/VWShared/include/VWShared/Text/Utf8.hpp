#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace vw {

/// Reads and writes text one character at a time.
class Utf8 {
public:
    /// Takes one character off the front of `text`, which must not be empty. Returns 0, and
    /// takes nothing, when it is not well-formed. The character with the number 0 counts as
    /// such.
    [[nodiscard]] static std::uint32_t take(std::string_view& text);

    /// `character` must be one that `take` can return.
    static void append(std::string& text, std::uint32_t character);
};

}  // namespace vw
