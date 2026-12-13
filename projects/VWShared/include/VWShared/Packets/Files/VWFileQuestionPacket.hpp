#pragma once

#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player wants a file from here on. The answer are VWFilePiecePackets. When the server asks,
/// the world has lost the file, and whoever has it offers it with a VWFileOfferPacket.
class VWFileQuestionPacket : public IVWTcpPacket<VWFileQuestionPacket> {
public:
    static constexpr PacketId kId = PacketId::FileQuestion;

    VWFileQuestionPacket(const Sha256::Digest& hash, std::uint32_t from)
        : hash_(hash), from_(from) {}

    [[nodiscard]] const Sha256::Digest& hash() const { return hash_; }
    [[nodiscard]] std::uint32_t from() const { return from_; }

private:
    friend class IVWPacket<VWFileQuestionPacket>;

    [[nodiscard]] static std::optional<VWFileQuestionPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    Sha256::Digest hash_;
    std::uint32_t from_;
};

}  // namespace vw::packets
