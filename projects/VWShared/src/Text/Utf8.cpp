#include <VWShared/Text/Utf8.hpp>

#include <bit>
#include <cstddef>

namespace vw {

std::uint32_t Utf8::take(std::string_view& text) {
    const auto first = static_cast<std::uint8_t>(text.front());
    const auto length = first < 0x80 ? 1 : std::countl_one(first);
    if (length > 4 || (first >= 0x80 && length < 2) ||
        text.size() < static_cast<std::size_t>(length)) {
        return 0;
    }
    auto character = length == 1 ? std::uint32_t{first} : first & (0x7FU >> length);
    for (const auto next : text.substr(1, static_cast<std::size_t>(length) - 1)) {
        const auto byte = static_cast<std::uint8_t>(next);
        if ((byte & 0xC0U) != 0x80U) {
            return 0;
        }
        character = character << 6U | (byte & 0x3FU);
    }
    constexpr std::uint32_t kLeast[] = {0, 1, 0x80, 0x800, 0x1'0000};
    const auto is_surrogate = character >= 0xD800 && character <= 0xDFFF;
    if (character < kLeast[length] || is_surrogate || character > 0x10'FFFF) {
        return 0;
    }
    text.remove_prefix(static_cast<std::size_t>(length));
    return character;
}

void Utf8::append(std::string& text, std::uint32_t character) {
    const auto add = [&](std::uint32_t byte) { text += static_cast<char>(byte); };
    if (character < 0x80) {
        add(character);
        return;
    }
    const auto more = character < 0x800 ? 1U : character < 0x1'0000 ? 2U : 3U;
    add((0xFF00U >> (more + 1U) & 0xFFU) | character >> (6U * more));
    for (auto left = more; left > 0; --left) {
        add(0x80U | (character >> (6U * (left - 1)) & 0x3FU));
    }
}

}  // namespace vw
