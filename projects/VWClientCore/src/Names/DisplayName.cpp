#include <VWClientCore/Names/DisplayName.hpp>

#include <VWShared/Packets/Session/VWHelloPacket.hpp>

namespace vw::client {
namespace {

/// Spaces, line breaks and other characters that draw nothing.
bool is_blank(char character) {
    const auto code = static_cast<unsigned char>(character);
    return code <= 0x20 || code == 0x7F;
}

bool continues_character(char character) {
    return (static_cast<unsigned char>(character) & 0xC0) == 0x80;
}

}  // namespace

std::string DisplayName::from(std::string_view typed) {
    std::string name;
    for (const auto character : typed) {
        if (!is_blank(character)) {
            name += character;
        } else if (!name.empty() && name.back() != ' ') {
            name += ' ';
        }
    }
    if (constexpr auto kMost = packets::VWHelloPacket::kMaxNameBytes; name.size() > kMost) {
        auto end = kMost;
        while (end > 0 && continues_character(name[end])) {
            --end;
        }
        name.resize(end);
    }
    if (name.ends_with(' ')) {
        name.pop_back();
    }
    return name.empty() ? std::string{kNobody} : name;
}

}  // namespace vw::client
