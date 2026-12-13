#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants to know what they may do with the land under or above a
/// place. A VWLandFactsPacket
/// answers, unless they ask too often.
class VWLandQuestionPacket : public IVWTcpPacket<VWLandQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::LandQuestion;

    VWLandQuestionPacket(std::uint32_t request, const wire::WorldPosition& place)
        : request_(request), place_(place) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const wire::WorldPosition& place() const { return place_; }

private:
    friend class IVWPacket<VWLandQuestionPacket>;

    [[nodiscard]] static std::optional<VWLandQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    wire::WorldPosition place_;
};

}  // namespace vw::packets
