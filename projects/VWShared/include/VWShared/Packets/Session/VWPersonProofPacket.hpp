#pragma once

#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <optional>

namespace vw::packets {

/// A headset says whose it is, before VWHello. Without it they are a guest, who owns
/// nothing.
class VWPersonProofPacket : public IVWTcpPacket<VWPersonProofPacket> {
public:
    static constexpr PacketId kId = PacketId::PersonProof;

    explicit VWPersonProofPacket(const PersonProof& proof) : proof_(proof) {}

    [[nodiscard]] const PersonProof& proof() const { return proof_; }

private:
    friend class IVWPacket<VWPersonProofPacket>;

    [[nodiscard]] static std::optional<VWPersonProofPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    PersonProof proof_;
};

}  // namespace vw::packets
