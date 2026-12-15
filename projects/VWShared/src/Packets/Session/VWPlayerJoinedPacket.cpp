#include <VWShared/Packets/Session/VWPlayerJoinedPacket.hpp>

#include <VWSchemas/session/PlayerJoined_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Session/VWHelloPacket.hpp>

#include <utility>

namespace vw::packets {

VWPlayerJoinedPacket::VWPlayerJoinedPacket(PlayerId player, std::string display_name,
                                           PersonId person, CompanionRole companion)
    : player_(player), display_name_(std::move(display_name)), person_(person), companion_(companion) {}

std::optional<VWPlayerJoinedPacket> VWPlayerJoinedPacket::do_parse(ByteView payload) {
    const auto joined = TablePayload<wire::PlayerJoined>::parse(payload);
    if (!joined || joined->table().display_name()->size() > VWHelloPacket::kMaxNameBytes) {
        return std::nullopt;
    }
    const auto companion = static_cast<CompanionRole>(joined->table().companion());
    if (companion > CompanionRole::Own) {
        return std::nullopt;
    }
    return VWPlayerJoinedPacket{PlayerId{joined->table().player_id()},
                                joined->table().display_name()->str(),
                                PersonId{joined->table().person_id()}, companion};
}

void VWPlayerJoinedPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto name = builder.CreateString(display_name_);
    const auto root = wire::CreatePlayerJoined(builder, static_cast<std::uint64_t>(player_), name,
                                               static_cast<std::uint64_t>(person_),
                                               static_cast<std::uint8_t>(companion_));
    TablePayload<wire::PlayerJoined>::append(builder, root, out);
}

}  // namespace vw::packets
