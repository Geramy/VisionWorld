#pragma once

#include <VWShared/Avatar/WearLook.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <utility>

namespace vw::packets {

/// A player has chosen how to look. The server answers with one VWLandAnswerPacket, after
/// the look is stored.
class VWLookRequestPacket : public IVWTcpPacket<VWLookRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::LookRequest;

    VWLookRequestPacket(std::uint32_t request, avatar::WearLook deed)
        : request_(request), deed_(std::move(deed)) {}

    /// Comes back in the answer. All requests of a player share one count.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const avatar::WearLook& deed() const { return deed_; }

private:
    friend class IVWPacket<VWLookRequestPacket>;

    [[nodiscard]] static std::optional<VWLookRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    avatar::WearLook deed_;
};

}  // namespace vw::packets
