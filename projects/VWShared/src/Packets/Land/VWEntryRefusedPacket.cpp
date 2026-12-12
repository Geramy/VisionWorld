#include <VWShared/Packets/Land/VWEntryRefusedPacket.hpp>

#include <VWSchemas/land/LandRights_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWEntryRefusedPacket> VWEntryRefusedPacket::do_parse(ByteView payload) {
    const auto refused = StructPayload<wire::EntryRefused>::read_exact(payload);
    return refused ? std::optional{VWEntryRefusedPacket{AreaId{refused->area()}}} : std::nullopt;
}

void VWEntryRefusedPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::EntryRefused>::append(
        wire::EntryRefused{static_cast<std::uint64_t>(area_)}, out);
}

}  // namespace vw::packets
