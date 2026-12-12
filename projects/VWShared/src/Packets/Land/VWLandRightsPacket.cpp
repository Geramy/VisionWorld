#include <VWShared/Packets/Land/VWLandRightsPacket.hpp>

#include <VWSchemas/land/LandRights_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWLandRightsPacket> VWLandRightsPacket::do_parse(ByteView payload) {
    const auto rights = StructPayload<wire::LandRights>::read_exact(payload);
    if (!rights) {
        return std::nullopt;
    }
    const auto area = rights->area() == 0 ? std::nullopt : std::optional{AreaId{rights->area()}};
    return VWLandRightsPacket{area, land::ActionSet::from_bits(rights->actions())};
}

void VWLandRightsPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::LandRights>::append(
        {static_cast<std::uint64_t>(area_.value_or(AreaId{})), actions_.bits()}, out);
}

}  // namespace vw::packets
