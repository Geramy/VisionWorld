#pragma once

#include <VWShared/Core/WorldProof.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <utility>

namespace vw::packets {

/// A server's answer to a VWWorldQuestionPacket.
class VWWorldProofPacket : public IVWTcpPacket<VWWorldProofPacket> {
public:
    static constexpr PacketId kId = PacketId::WorldProof;

    explicit VWWorldProofPacket(WorldProof proof) : proof_(std::move(proof)) {}

    [[nodiscard]] const WorldProof& proof() const { return proof_; }

private:
    friend class IVWPacket<VWWorldProofPacket>;

    [[nodiscard]] static std::optional<VWWorldProofPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    WorldProof proof_;
};

}  // namespace vw::packets
