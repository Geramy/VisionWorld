#include <VWClientCore/Names/DisplayName.hpp>

#include <VWShared/Text/PlainText.hpp>
#include <VWShared/Text/RudeWords.hpp>

namespace vw::client {

std::string DisplayName::from(std::string_view typed) {
    const auto name = PlainText::shortened(typed, PlainText::Lines::One,
                                           packets::VWHelloPacket::kMaxNameBytes);
    return name.empty() || RudeWords::are_in_name(name) ? std::string{kNobody} : name;
}

}  // namespace vw::client
