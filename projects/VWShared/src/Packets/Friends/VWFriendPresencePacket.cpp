#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>

#include <VWSchemas/friends/FriendPresence_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWFriendPresencePacket> VWFriendPresencePacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::FriendPresence>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& row = parsed->table();
    land::FriendPresence presence{.is_online = row.is_online(),
                                  .city = {},
                                  .city_name = {},
                                  .player = {}};
    if (row.city() != nullptr) {
        presence.city = LandWire::read(*row.city());
        if (!presence.city) {
            return std::nullopt;
        }
    }
    if (row.city_name() != nullptr) {
        presence.city_name = row.city_name()->str();
    }
    if (row.player() != 0) {
        presence.player = PlayerId{row.player()};
    }
    return VWFriendPresencePacket{PersonId{row.person()}, std::move(presence)};
}

void VWFriendPresencePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto name = presence_.city_name.empty() ? flatbuffers::Offset<flatbuffers::String>{}
                                                  : builder.CreateString(presence_.city_name);
    const auto city = LandWire::write(presence_.city.value_or(land::CityPlace{}));
    const auto root = wire::CreateFriendPresence(
        builder, static_cast<std::uint64_t>(person_), presence_.is_online,
        presence_.city ? &city : nullptr, name,
        static_cast<std::uint64_t>(presence_.player.value_or(PlayerId{})));
    TablePayload<wire::FriendPresence>::append(builder, root, out);
}

}  // namespace vw::packets
