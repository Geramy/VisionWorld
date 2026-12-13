#include <VWShared/Text/PlainText.hpp>

#include <VWShared/Text/Utf8.hpp>

#include <algorithm>

namespace vw {
namespace {

struct Range {
    std::uint32_t first;
    std::uint32_t last;
};

bool is_in(std::uint32_t character, const auto& ranges) {
    return std::ranges::any_of(ranges, [&](const Range& range) {
        return character >= range.first && character <= range.last;
    });
}

/// Draws nothing, or turns the direction of what comes after it.
constexpr Range kForbidden[] = {
    {0x00, 0x08},         {0x0E, 0x1F},     {0x7F, 0x84},     {0x86, 0x9F},     {0xAD, 0xAD},
    {0x034F, 0x034F},     {0x061C, 0x061C}, {0x115F, 0x1160}, {0x17B4, 0x17B5}, {0x180B, 0x180F},
    {0x200B, 0x200B},     {0x200E, 0x200F}, {0x202A, 0x202E}, {0x2060, 0x206F}, {0x2800, 0x2800},
    {0x3164, 0x3164},     {0xE000, 0xF8FF}, {0xFDD0, 0xFDEF}, {0xFEFF, 0xFEFF}, {0xFFA0, 0xFFA0},
    {0xFFF0, 0xFFFB},     {0xFFFE, 0xFFFF}, {0x1D173, 0x1D17A}, {0xE0000, 0x10FFFF},
};

constexpr Range kLineBreaks[] = {{0x0A, 0x0D}, {0x85, 0x85}, {0x2028, 0x2029}};
constexpr Range kSpaces[] = {{0x09, 0x09},     {0x20, 0x20},     {0xA0, 0xA0},    {0x1680, 0x1680},
                             {0x2000, 0x200A}, {0x202F, 0x202F}, {0x205F, 0x205F}, {0x3000, 0x3000}};

/// Hangs on the character before it, or joins it to the next.
constexpr Range kMarks[] = {{0x0300, 0x036F}, {0x0483, 0x0489}, {0x0591, 0x05BD}, {0x0610, 0x061A},
                            {0x064B, 0x065F}, {0x0E31, 0x0E31}, {0x0E34, 0x0E3A}, {0x0E47, 0x0E4E},
                            {0x1AB0, 0x1AFF}, {0x1DC0, 0x1DFF}, {0x200C, 0x200D}, {0x20D0, 0x20FF},
                            {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F}};

/// More than any language puts on one letter. A tall pile covers the lines above it.
constexpr int kMostMarks = 4;
constexpr int kMostLineBreaks = 2;

class Cleaner {
public:
    Cleaner(PlainText::Lines lines, std::size_t most_bytes)
        : lines_(lines), most_bytes_(most_bytes) {}

    /// Returns false when there is no more room.
    bool add(std::uint32_t character) {
        if (is_in(character, kForbidden)) {
            return true;
        }
        if (is_in(character, kLineBreaks)) {
            ++line_breaks_;
            return true;
        }
        if (is_in(character, kSpaces)) {
            has_space_ = true;
            return true;
        }
        const auto is_mark = is_in(character, kMarks);
        // Alone it would hang on whatever stands before the text.
        if (is_mark && (text_.empty() || marks_ >= kMostMarks || has_space_ || line_breaks_ > 0)) {
            return true;
        }
        std::string next = text_.empty() ? std::string{} : gap();
        Utf8::append(next, character);
        if (text_.size() + next.size() > most_bytes_) {
            return false;
        }
        text_ += next;
        marks_ = is_mark ? marks_ + 1 : 0;
        has_space_ = false;
        line_breaks_ = 0;
        return true;
    }

    [[nodiscard]] std::string take() { return std::move(text_); }

private:
    [[nodiscard]] std::string gap() const {
        if (line_breaks_ > 0 && lines_ == PlainText::Lines::Many) {
            return std::string(static_cast<std::size_t>(std::min(line_breaks_, kMostLineBreaks)),
                               '\n');
        }
        return has_space_ || line_breaks_ > 0 ? " " : "";
    }

    PlainText::Lines lines_;
    std::size_t most_bytes_;
    std::string text_;
    int marks_ = 0;
    int line_breaks_ = 0;
    bool has_space_ = false;
};

}  // namespace

std::string PlainText::from(std::string_view text, Lines lines) {
    return shortened(text, lines, std::string::npos);
}

std::string PlainText::shortened(std::string_view text, Lines lines, std::size_t most_bytes) {
    Cleaner cleaner{lines, most_bytes};
    while (!text.empty()) {
        // Windows ends its lines with two characters.
        if (text.starts_with("\r\n")) {
            text.remove_prefix(1);
        }
        const auto character = Utf8::take(text);
        if (character == 0) {
            text.remove_prefix(1);
        } else if (!cleaner.add(character)) {
            break;
        }
    }
    return cleaner.take();
}

std::optional<std::string> PlainText::while_typing(std::string_view text, Lines lines,
                                                   std::size_t most_bytes) {
    if (text.size() > most_bytes) {
        return std::nullopt;
    }
    std::string typed;
    while (!text.empty()) {
        if (text.starts_with("\r\n")) {
            text.remove_prefix(1);
        }
        const auto character = Utf8::take(text);
        if (character == 0) {
            text.remove_prefix(1);
        } else if (is_in(character, kLineBreaks)) {
            typed += lines == Lines::Many ? '\n' : ' ';
        } else if (!is_in(character, kForbidden)) {
            Utf8::append(typed, character);
        }
    }
    return typed;
}

std::size_t PlainText::length_of(std::string_view text) {
    return static_cast<std::size_t>(std::ranges::count_if(
        text, [](char one) { return (static_cast<std::uint8_t>(one) & 0xC0U) != 0x80U; }));
}

}  // namespace vw
