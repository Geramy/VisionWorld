#include <VWShared/Packets/Land/VWLandQuestionPacket.hpp>

#include <VWSchemas/land/LandFacts_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWLandQuestionPacket> VWLandQuestionPacket::do_parse(ByteView payload) {
    const auto question = StructPayload<wire::LandQuestion>::read_exact(payload);
    if (!question) {
        return std::nullopt;
    }
    const auto tile = LandWire::read_tile(question->tile());
    return tile ? std::optional{VWLandQuestionPacket{question->request(),
                                                     LandWire::read(question->city()), *tile}}
                : std::nullopt;
}

void VWLandQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandQuestion>::append(
        {request_, LandWire::write(city_), LandWire::write(tile_)}, out);
}

}  // namespace vw::packets
