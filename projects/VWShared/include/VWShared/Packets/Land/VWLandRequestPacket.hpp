#pragma once

#include <VWShared/Land/LandRequest.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player wants to do something with land. The server answers every request with one
/// VWLandAnswerPacket, after the change is stored.
class VWLandRequestPacket : public IVWTcpPacket<VWLandRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::LandRequest;

    VWLandRequestPacket(std::uint32_t request, land::LandRequest deed)
        : request_(request), deed_(std::move(deed)) {}

    /// Comes back in the answer. Land requests and group requests share one count.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::LandRequest& deed() const { return deed_; }

private:
    friend class IVWPacket<VWLandRequestPacket>;

    [[nodiscard]] static std::optional<VWLandRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::LandRequest deed_;
};

}  // namespace vw::packets
