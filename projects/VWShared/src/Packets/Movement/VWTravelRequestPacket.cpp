#include <VWShared/Packets/Movement/VWTravelRequestPacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWTravelRequestPacket> VWTravelRequestPacket::do_parse(ByteView payload) {
    const auto travel = StructPayload<wire::TravelRequest>::read_exact(payload);
    // Whoever goes to a person names no place.
    return travel && (travel->player_id() != 0 || is_valid(travel->place()))
               ? std::optional{VWTravelRequestPacket{*travel}}
               : std::nullopt;
}

void VWTravelRequestPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::TravelRequest>::append(travel_, out);
}

}  // namespace vw::packets
