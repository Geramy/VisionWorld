#pragma once

#include <VWSchemas/movement/Move_generated.h>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

namespace vw::packets {

/// Where a headset says its player is. The server checks it against what the
/// player could have done before anyone else sees it.
class VWMovePacket : public IVWUdpPacket<VWMovePacket> {
public:
    static constexpr PacketId kId = PacketId::Move;

    explicit VWMovePacket(const wire::Move& move) : move_(move) {}

    [[nodiscard]] const wire::Move& move() const { return move_; }
    [[nodiscard]] static bool is_valid_move(const wire::Move& move);
    [[nodiscard]] constexpr std::uint16_t first_arc_ms() const { return 0; }
    [[nodiscard]] constexpr std::optional<std::uint16_t> jump_age_ms() const { return std::nullopt; }

private:
    friend class IVWPacket<VWMovePacket>;

    [[nodiscard]] static std::optional<VWMovePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    wire::Move move_;
};

}  // namespace vw::packets
