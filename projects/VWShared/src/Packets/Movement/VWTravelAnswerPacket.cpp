#include <VWShared/Packets/Movement/VWTravelAnswerPacket.hpp>

#include <VWSchemas/movement/Travel_generated.h>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWTravelAnswerPacket> VWTravelAnswerPacket::do_parse(ByteView payload) {
    const auto answer = StructPayload<wire::TravelAnswer>::read_exact(payload);
    if (!answer || !is_valid(answer->position()) ||
        answer->result() > static_cast<std::uint8_t>(TravelResult::PersonNotHere)) {
        return std::nullopt;
    }
    return VWTravelAnswerPacket{answer->request(), TravelResult{answer->result()},
                                answer->position()};
}

void VWTravelAnswerPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::TravelAnswer>::append(
        {request_, static_cast<std::uint8_t>(result_), position_}, out);
}

}  // namespace vw::packets
