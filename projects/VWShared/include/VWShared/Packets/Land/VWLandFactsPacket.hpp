#pragma once

#include <VWShared/Land/LandFacts.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// What the server says to a VWLandQuestionPacket. Things can change a moment later, so it
/// checks everything again when the player asks for it.
class VWLandFactsPacket : public IVWTcpPacket<VWLandFactsPacket> {
public:
    static constexpr PacketId kId = PacketId::LandFacts;

    VWLandFactsPacket(std::uint32_t request, const land::LandFacts& facts)
        : request_(request), facts_(facts) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    [[nodiscard]] const land::LandFacts& facts() const { return facts_; }

private:
    friend class IVWPacket<VWLandFactsPacket>;

    [[nodiscard]] static std::optional<VWLandFactsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    land::LandFacts facts_;
};

}  // namespace vw::packets
