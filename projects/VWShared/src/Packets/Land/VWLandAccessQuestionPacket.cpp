#include <VWShared/Packets/Land/VWLandAccessQuestionPacket.hpp>

#include <VWSchemas/land/LandAccess_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWLandAccessQuestionPacket> VWLandAccessQuestionPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::LandAccessQuestion>::read_exact(payload);
    return read ? std::optional{VWLandAccessQuestionPacket{read->request(), AreaId{read->area()}}}
                : std::nullopt;
}

void VWLandAccessQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandAccessQuestion>::append(
        {static_cast<std::uint64_t>(area_), request_}, out);
}

}  // namespace vw::packets
