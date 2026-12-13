#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Things/ThingRequest.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants to put something on land, change it or take it away. The server answers
/// every request with one VWLandAnswerPacket, after the change is stored.
class VWThingRequestPacket : public IVWTcpPacket<VWThingRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::ThingRequest;

    VWThingRequestPacket(std::uint32_t request, const things::ThingRequest& deed)
        : request_(request), deed_(deed) {}

    /// Comes back in the answer. It shares one count with requests about land.
    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const things::ThingRequest& deed() const { return deed_; }

private:
    friend class IVWPacket<VWThingRequestPacket>;

    [[nodiscard]] static std::optional<VWThingRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    things::ThingRequest deed_;
};

}  // namespace vw::packets
