#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Objects/LooseHandCheck.hpp>

namespace vw::packets {

using Payload = StructPayload<wire::LooseGrip>;

std::optional<VWLooseGripPacket> VWLooseGripPacket::do_parse(ByteView payload) {
    const auto grip = Payload::read_exact(payload);
    if (!grip || grip->is_taking() > 1 || !LooseHandCheck::is_valid(grip->at())) {
        return std::nullopt;
    }
    return VWLooseGripPacket{grip->at(), grip->is_taking() == 1};
}

void VWLooseGripPacket::do_write(ByteBuffer& out) const {
    Payload::append({hand_, static_cast<std::uint8_t>(is_taking_ ? 1 : 0)}, out);
}

}  // namespace vw::packets
