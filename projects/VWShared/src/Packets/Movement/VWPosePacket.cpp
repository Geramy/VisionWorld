#include <VWShared/Packets/Movement/VWPosePacket.hpp>

#include <VWShared/Avatar/PoseWire.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWPosePacket> VWPosePacket::do_parse(ByteView payload) {
    const auto pose = StructPayload<wire::Pose>::read_exact(payload);
    const auto body = pose ? avatar::PoseWire::read(*pose) : std::nullopt;
    return body ? std::optional{VWPosePacket{pose->time_ms(), *body}} : std::nullopt;
}

void VWPosePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::Pose>::append(avatar::PoseWire::write(time_ms_, body_), out);
}

}  // namespace vw::packets
