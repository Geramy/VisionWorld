#include <VWShared/Packets/Looks/VWLookRequestPacket.hpp>

#include <VWSchemas/looks/LookRequest_generated.h>
#include <VWShared/Avatar/LookWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWLookRequestPacket> VWLookRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::LookRequest>::parse(payload);
    auto look = request ? avatar::LookWire::read(*request->table().look()) : std::nullopt;
    return look ? std::optional{VWLookRequestPacket{request->table().request(), {std::move(*look)}}}
                : std::nullopt;
}

void VWLookRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto look = avatar::LookWire::write(builder, deed_.look);
    TablePayload<wire::LookRequest>::append(
        builder, wire::CreateLookRequest(builder, request_, look), out);
}

}  // namespace vw::packets
