#include <VWShared/Packets/Looks/VWPlayerLookPacket.hpp>

#include <VWSchemas/looks/PlayerLook_generated.h>
#include <VWShared/Avatar/LookWire.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWPlayerLookPacket> VWPlayerLookPacket::do_parse(ByteView payload) {
    const auto packet = TablePayload<wire::PlayerLook>::parse(payload);
    if (!packet) {
        return std::nullopt;
    }
    const PlayerId player{packet->table().player()};
    const auto* written = packet->table().look();
    if (written == nullptr) {
        return VWPlayerLookPacket{player, nullptr};
    }
    auto look = avatar::LookWire::read(*written);
    return look ? std::optional{VWPlayerLookPacket{
                      player, std::make_shared<const avatar::AvatarLook>(std::move(*look))}}
                : std::nullopt;
}

void VWPlayerLookPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto look = look_ == nullptr ? flatbuffers::Offset<wire::Look>{}
                                       : avatar::LookWire::write(builder, *look_);
    TablePayload<wire::PlayerLook>::append(
        builder, wire::CreatePlayerLook(builder, static_cast<std::uint64_t>(player_), look), out);
}

}  // namespace vw::packets
