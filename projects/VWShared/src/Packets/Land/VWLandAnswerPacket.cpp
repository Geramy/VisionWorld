#include <VWShared/Packets/Land/VWLandAnswerPacket.hpp>

#include <VWSchemas/land/LandAnswer_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWLandAnswerPacket> VWLandAnswerPacket::do_parse(ByteView payload) {
    const auto answer = StructPayload<wire::LandAnswer>::read_exact(payload);
    if (!answer || !LandWire::is_refusal(answer->refusal())) {
        return std::nullopt;
    }
    const auto why = LandWire::read_refusal(answer->refusal());
    return why ? refused(answer->request(), *why) : done(answer->request(), answer->made());
}

void VWLandAnswerPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandAnswer>::append(
        {made_, request_, LandWire::write_refusal(refusal_)}, out);
}

}  // namespace vw::packets
