#pragma once

#include <VWShared/Land/Term.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// The server's answer to a VWHelloPacket of someone who may not come in, because those
/// who run the world decided so.
class VWSuspendedPacket : public IVWTcpPacket<VWSuspendedPacket> {
public:
    static constexpr PacketId kId = PacketId::Suspended;
    /// Apps with an older protocol do not know it and would wait for another answer.
    static constexpr std::uint32_t kSinceVersion = 10;

    explicit VWSuspendedPacket(const land::Term& term) : term_(term) {}

    [[nodiscard]] const land::Term& term() const { return term_; }

private:
    friend class IVWPacket<VWSuspendedPacket>;

    [[nodiscard]] static std::optional<VWSuspendedPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    land::Term term_;
};

}  // namespace vw::packets
