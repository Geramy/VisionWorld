#pragma once

#include <VWSchemas/objects/LooseMoves_generated.h>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::packets {

/// How some of the loose things around a player move. One that is lost does not matter: where
/// a thing comes to rest is told in VWLooseNewsPacket.
class VWLooseMovesPacket : public IVWUdpPacket<VWLooseMovesPacket> {
public:
    static constexpr PacketId kId = PacketId::LooseMoves;
    static constexpr std::size_t kMaxMoves =
        (kMaxUnreliableFrameBytes - 1 - sizeof(wire::LooseMovesHeader)) / sizeof(wire::LooseMove);

    /// The moves are measured from `origin`. Those beyond kMaxMoves are left out.
    VWLooseMovesPacket(std::uint32_t server_tick, const globe::Place& origin,
                       std::vector<wire::LooseMove> moves);

    [[nodiscard]] std::uint32_t server_tick() const { return server_tick_; }
    [[nodiscard]] const globe::Place& origin() const { return origin_; }
    [[nodiscard]] const std::vector<wire::LooseMove>& moves() const { return moves_; }

private:
    friend class IVWPacket<VWLooseMovesPacket>;

    [[nodiscard]] static std::optional<VWLooseMovesPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t server_tick_;
    globe::Place origin_;
    std::vector<wire::LooseMove> moves_;
};

}  // namespace vw::packets
