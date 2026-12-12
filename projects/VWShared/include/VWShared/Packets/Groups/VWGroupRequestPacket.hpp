#pragma once

#include <VWShared/Land/GroupRequest.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player wants to do something with a group. The server answers every request with
/// one VWLandAnswerPacket, after the change is stored.
class VWGroupRequestPacket : public IVWTcpPacket<VWGroupRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::GroupRequest;

    VWGroupRequestPacket(std::uint32_t request, land::GroupRequest deed)
        : request_(request), deed_(std::move(deed)) {}

    /// Comes back in the answer. Land requests and group requests share one count.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::GroupRequest& deed() const { return deed_; }

private:
    friend class IVWPacket<VWGroupRequestPacket>;

    [[nodiscard]] static std::optional<VWGroupRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::GroupRequest deed_;
};

}  // namespace vw::packets
