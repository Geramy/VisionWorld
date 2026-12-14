#include <VWShared/Packets/Movement/VWMovePacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <cmath>

namespace vw::packets {

std::optional<VWMovePacket> VWMovePacket::do_parse(ByteView payload) {
    const auto move = StructPayload<wire::Move>::read_exact(payload);
    if (!move || !is_valid_move(*move)) {
        return std::nullopt;
    }
    return VWMovePacket{*move};
}

bool VWMovePacket::is_valid_move(const wire::Move& move) {
    return is_valid(move.position()) && is_finite(move.velocity()) && std::isfinite(move.yaw());
}

void VWMovePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::Move>::append(move_, out);
}

}  // namespace vw::packets
