#pragma once

#include <string>
#include <string_view>

namespace vw {

/// Makes capital and small letters the same, for searching: Latin, Greek and Cyrillic.
/// Other scripts have no capitals or stay as they are.
struct LetterCase {
    /// `text` must be well-formed, as PlainText makes it.
    [[nodiscard]] static std::string lowered(std::string_view text);
};

}  // namespace vw
