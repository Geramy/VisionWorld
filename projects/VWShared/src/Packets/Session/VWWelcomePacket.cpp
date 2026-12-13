#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <VWSchemas/session/Welcome_generated.h>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <cmath>

namespace vw::packets {

std::optional<VWWelcomePacket> VWWelcomePacket::do_parse(ByteView payload) {
    const auto welcome = TablePayload<wire::Welcome>::parse(payload);
    if (!welcome) {
        return std::nullopt;
    }

    const auto& table = welcome->table();
    if (table.tick_rate_hz() == 0 || !is_valid(*table.spawn()) ||
        !std::isfinite(table.yaw())) {
        return std::nullopt;
    }
    return VWWelcomePacket{PlayerId{table.player_id()}, table.tick_rate_hz(), *table.spawn(),
                           PersonId{table.person_id()}, table.yaw()};
}

void VWWelcomePacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = wire::CreateWelcome(builder, static_cast<std::uint64_t>(player_),
                                          tick_rate_hz_, &spawn_,
                                          static_cast<std::uint64_t>(person_), yaw_);
    TablePayload<wire::Welcome>::append(builder, root, out);
}

}  // namespace vw::packets
