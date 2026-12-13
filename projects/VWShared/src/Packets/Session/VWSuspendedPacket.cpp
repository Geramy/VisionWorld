#include <VWShared/Packets/Session/VWSuspendedPacket.hpp>

#include <VWSchemas/session/Suspended_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <chrono>

namespace vw::packets {

std::optional<VWSuspendedPacket> VWSuspendedPacket::do_parse(ByteView payload) {
    const auto suspended = StructPayload<wire::Suspended>::read_exact(payload);
    if (!suspended) {
        return std::nullopt;
    }
    land::Term term;
    if (suspended->until() != 0) {
        term.until = land::Time{std::chrono::seconds{suspended->until()}};
    }
    return VWSuspendedPacket{term};
}

void VWSuspendedPacket::do_write(ByteBuffer& out) const {
    const std::int64_t until = term_.until ? term_.until->time_since_epoch().count() : 0;
    StructPayload<wire::Suspended>::append(wire::Suspended{until}, out);
}

}  // namespace vw::packets
