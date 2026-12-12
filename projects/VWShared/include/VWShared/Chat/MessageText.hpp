#pragma once

#include <VWShared/Text/PlainText.hpp>

#include <cstddef>
#include <string>
#include <string_view>

namespace vw::chat {

/// What can stand in a message.
struct MessageText {
    static constexpr std::size_t kMostCharacters = 500;
    static constexpr std::size_t kMostBytes = kMostCharacters * 4;

    /// Makes what someone typed fit to send. Empty when nothing is left of it.
    [[nodiscard]] static std::string from(std::string_view typed) {
        return PlainText::from(typed, PlainText::Lines::Many);
    }

    /// Whether the text can be sent as it is.
    [[nodiscard]] static bool is_valid(std::string_view text) {
        return !text.empty() && text.size() <= kMostBytes &&
               PlainText::length_of(text) <= kMostCharacters && from(text) == text;
    }
};

}  // namespace vw::chat
