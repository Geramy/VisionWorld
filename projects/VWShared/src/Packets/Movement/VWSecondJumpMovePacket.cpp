#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Movement/VWSecondJumpMovePacket.hpp>

#include <algorithm>
#include <limits>

namespace vw::packets {
namespace {

std::uint16_t milliseconds(float seconds) {
    constexpr float max_ms = std::numeric_limits<std::uint16_t>::max();
    return static_cast<std::uint16_t>(std::clamp(seconds * 1000.0F, 0.0F, max_ms));
}

}  // namespace

VWSecondJumpMovePacket::VWSecondJumpMovePacket(const wire::Move& move, const JumpArc::Extra& ages)
    : VWSecondJumpMovePacket(move, std::max(std::uint16_t{1}, milliseconds(ages.first_seconds)),
                             milliseconds(ages.second_seconds)) {}

std::optional<VWSecondJumpMovePacket> VWSecondJumpMovePacket::do_parse(ByteView payload) {
    const auto move = StructPayload<wire::SecondJumpMove>::read_exact(payload);
    if (!move || move->first_arc_ms() == 0 || !VWMovePacket::is_valid_move(move->move())) {
        return std::nullopt;
    }
    return VWSecondJumpMovePacket{move->move(), move->first_arc_ms(), move->jump_age_ms()};
}

void VWSecondJumpMovePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::SecondJumpMove>::append(move_, out);
}

}  // namespace vw::packets
