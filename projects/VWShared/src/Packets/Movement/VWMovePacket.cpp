#include <VWShared/Packets/Movement/VWMovePacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>
#include <cstring>
#include <type_traits>

namespace vw::packets {

static_assert(std::is_trivially_copyable_v<wire::Move>);

std::optional<VWMovePacket> VWMovePacket::do_parse(ByteView payload) {
    if (payload.size() != sizeof(wire::Move)) {
        return std::nullopt;
    }

    wire::Move move;
    std::memcpy(&move, payload.data(), sizeof(move));

    if (!is_valid(move.position()) || !is_finite(move.velocity()) || !std::isfinite(move.yaw())) {
        return std::nullopt;
    }
    return VWMovePacket{move};
}

void VWMovePacket::do_write(ByteBuffer& out) const {
    const auto bytes = std::as_bytes(std::span{&move_, 1});
    out.insert(out.end(), bytes.begin(), bytes.end());
}

}  // namespace vw::packets
