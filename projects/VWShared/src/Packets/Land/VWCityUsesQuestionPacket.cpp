#include <VWShared/Packets/Land/VWCityUsesQuestionPacket.hpp>

#include <VWSchemas/land/CityUses_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWCityUsesQuestionPacket> VWCityUsesQuestionPacket::do_parse(ByteView payload) {
    const auto question = StructPayload<wire::CityUsesQuestion>::read_exact(payload);
    if (!question) {
        return std::nullopt;
    }
    const land::CitySquare square{LandWire::read(question->corner())};
    return square.is_valid()
               ? std::optional{VWCityUsesQuestionPacket{question->request(), square}}
               : std::nullopt;
}

void VWCityUsesQuestionPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::CityUsesQuestion>::append({request_, LandWire::write(square_.corner)},
                                                  out);
}

}  // namespace vw::packets
