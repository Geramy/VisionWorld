#include <VWShared/Packets/Session/VWPersonProofPacket.hpp>

#include <VWSchemas/session/PersonProof_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <algorithm>

namespace vw::packets {

std::optional<VWPersonProofPacket> VWPersonProofPacket::do_parse(ByteView payload) {
    const auto wire = StructPayload<wire::PersonProof>::read_exact(payload);
    if (!wire) {
        return std::nullopt;
    }
    PersonProof proof;
    std::ranges::copy(*wire->person(), proof.person.bytes.begin());
    std::ranges::copy(*wire->signature(), proof.signature.begin());
    return VWPersonProofPacket{proof};
}

void VWPersonProofPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::PersonProof>::append(
        wire::PersonProof{proof_.person.bytes, proof_.signature}, out);
}

}  // namespace vw::packets
