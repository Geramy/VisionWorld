#include <VWClientCore/Names/DisplayName.hpp>

#include <VWShared/Packets/Session/VWHelloPacket.hpp>
#include <VWShared/Text/PlainText.hpp>

namespace vw::client {

std::string DisplayName::from(std::string_view typed) {
    const auto name = PlainText::shortened(typed, PlainText::Lines::One,
                                           packets::VWHelloPacket::kMaxNameBytes);
    return name.empty() ? std::string{kNobody} : name;
}

}  // namespace vw::client
