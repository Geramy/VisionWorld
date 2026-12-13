#pragma once

#include <string>
#include <string_view>

namespace vw {

/// Finds insults and other rude words, in English. It looks at whole words, so ordinary ones
/// that contain a rude one are left alone. It knows the usual tricks, such as digits for
/// letters, but anyone determined gets around it: people can also report, mute and block.
class RudeWords {
public:
    /// The text with a dot for each letter of a rude word. Mild ones stay.
    [[nodiscard]] static std::string covered(std::string_view text);

    /// Whether nobody may be called this, and nothing either.
    [[nodiscard]] static bool are_in_name(std::string_view name);
};

}  // namespace vw
