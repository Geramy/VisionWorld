#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <vector>

namespace vw::packets {

/// Everybody whose device this one may exchange voices and movements with from now on.
class VWNeighboursPacket : public IVWTcpPacket<VWNeighboursPacket> {
public:
    static constexpr PacketId kId = PacketId::Neighbours;

    /// Those beyond Neighbour::kMost are left out.
    explicit VWNeighboursPacket(std::vector<PlayerId> players);

    [[nodiscard]] const std::vector<PlayerId>& players() const { return players_; }

private:
    friend class IVWPacket<VWNeighboursPacket>;

    [[nodiscard]] static std::optional<VWNeighboursPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::vector<PlayerId> players_;
};

}  // namespace vw::packets
