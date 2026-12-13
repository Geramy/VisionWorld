#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>

#include <VWSchemas/land/CityUses_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWCityUsesQuestionPacket> VWCityUsesQuestionPacket::do_parse(ByteView payload) {
    const auto question = StructPayload<wire::CityUsesQuestion>::read_exact(payload);
    return question && is_valid(question->around()) &&
                   question->metres() <= land::CityUses::kMostMetres
               ? std::optional{VWCityUsesQuestionPacket{question->request(), question->around(),
                                                        question->metres()}}
               : std::nullopt;
}

void VWCityUsesQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::CityUsesQuestion>::append({around_, request_, metres_}, out);
}

}  // namespace vw::packets
