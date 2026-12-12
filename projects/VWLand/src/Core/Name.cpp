#include <VWLand/Core/Name.hpp>

#include <bit>
#include <cstdint>

namespace vw::land {
namespace {

/// Takes one character off the front. 0 when it is not well-formed UTF-8, or the
/// character with the number 0.
std::uint32_t take_character(std::string_view& text) {
    const auto first = static_cast<std::uint8_t>(text.front());
    const auto length = first < 0x80 ? 1 : std::countl_one(first);
    if (length > 4 || (first >= 0x80 && length < 2) || text.size() < static_cast<std::size_t>(length)) {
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
    text.remove_prefix(static_cast<std::size_t>(length));
    constexpr std::uint32_t kLeast[] = {0, 0, 0x80, 0x800, 0x1'0000};
    const auto is_surrogate = character >= 0xD800 && character <= 0xDFFF;
    return character < kLeast[length] || is_surrogate || character > 0x10'FFFF ? 0 : character;
}

}  // namespace

bool is_name(std::string_view text) {
    if (text.empty() || text.size() > kMaxNameBytes) {
        return false;
    }
    while (!text.empty()) {
        const auto character = take_character(text);
        if (character < 0x20 || (character >= 0x7F && character < 0xA0)) {
            return false;
        }
    }
    return true;
}

}  // namespace vw::land
