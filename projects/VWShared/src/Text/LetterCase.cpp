#include <VWShared/Text/LetterCase.hpp>

#include <VWShared/Text/Utf8.hpp>

#include <cstdint>

namespace vw {
namespace {

constexpr bool is_between(std::uint32_t value, std::uint32_t first, std::uint32_t last) {
    return value >= first && value <= last;
}

constexpr std::uint32_t lowered(std::uint32_t c) {
    if (is_between(c, 'A', 'Z') || (is_between(c, 0xC0, 0xDE) && c != 0xD7) ||
        (is_between(c, 0x391, 0x3A9) && c != 0x3A2) || is_between(c, 0x410, 0x42F)) {
        return c + 32;
    }
    if (is_between(c, 0x400, 0x40F)) {
        return c + 80;
    }
    // Here capital and small letters take turns, and it changes twice which comes first.
    if (is_between(c, 0x139, 0x148) || is_between(c, 0x179, 0x17E)) {
        return c + c % 2;
    }
    if ((is_between(c, 0x100, 0x12F) || is_between(c, 0x132, 0x137) || is_between(c, 0x14A, 0x177))) {
        return c | 1U;
    }
    return c == 0x178 ? 0xFF : c;
}

}  // namespace

std::string LetterCase::lowered(std::string_view text) {
    std::string low;
    low.reserve(text.size());
    while (!text.empty()) {
        const auto character = Utf8::take(text);
        if (character == 0) {
            break;
        }
        Utf8::append(low, vw::lowered(character));
    }
    return low;
}

}  // namespace vw
