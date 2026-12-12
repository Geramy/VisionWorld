#include <VWShared/Packets/Session/VWHelloPacket.hpp>

#include <VWSchemas/session/Hello_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <utility>

namespace vw::packets {

VWHelloPacket::VWHelloPacket(std::uint32_t protocol_version, std::string display_name)
    : protocol_version_(protocol_version), display_name_(std::move(display_name)) {}

std::optional<VWHelloPacket> VWHelloPacket::do_parse(ByteView payload) {
    const auto hello = TablePayload<wire::Hello>::parse(payload);
    if (!hello) {
        return std::nullopt;
    }

    const auto* name = hello->table().display_name();
    if (name->size() == 0 || name->size() > kMaxNameBytes) {
        return std::nullopt;
    }
    return VWHelloPacket{hello->table().protocol_version(), name->str()};
}

void VWHelloPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto name = builder.CreateString(display_name_);
    TablePayload<wire::Hello>::append(builder, wire::CreateHello(builder, protocol_version_, name), out);
}

}  // namespace vw::packets
