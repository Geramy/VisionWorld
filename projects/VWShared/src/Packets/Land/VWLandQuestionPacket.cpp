#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

#include <VWSchemas/land/LandFacts_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWLandQuestionPacket> VWLandQuestionPacket::do_parse(ByteView payload) {
    const auto question = StructPayload<wire::LandQuestion>::read_exact(payload);
    return question && is_valid(question->place())
               ? std::optional{VWLandQuestionPacket{question->request(), question->place()}}
               : std::nullopt;
}

void VWLandQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandQuestion>::append({place_, request_}, out);
}

}  // namespace vw::packets
