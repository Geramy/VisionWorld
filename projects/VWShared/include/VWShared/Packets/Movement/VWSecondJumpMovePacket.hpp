#pragma once

#include <VWSchemas/movement/SecondJumpMove_generated.h>
#include <VWShared/Movement/JumpArc.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

namespace vw::packets {

/// The usual movement and how long the second arc has been in progress.
class VWSecondJumpMovePacket : public IVWUdpPacket<VWSecondJumpMovePacket> {
public:
    static constexpr PacketId kId = PacketId::SecondJumpMove;

    VWSecondJumpMovePacket(const wire::Move& move, std::uint16_t first_arc_ms, std::uint16_t jump_age_ms)
        : move_(move, first_arc_ms, jump_age_ms) {}
    VWSecondJumpMovePacket(const wire::Move& move, const JumpArc::Extra& ages);

    [[nodiscard]] const wire::Move& move() const { return move_.move(); }
    [[nodiscard]] std::uint16_t first_arc_ms() const { return move_.first_arc_ms(); }
    [[nodiscard]] std::uint16_t jump_age_ms() const { return move_.jump_age_ms(); }

private:
    friend class IVWPacket<VWSecondJumpMovePacket>;

    [[nodiscard]] static std::optional<VWSecondJumpMovePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    wire::SecondJumpMove move_;
};

}  // namespace vw::packets
