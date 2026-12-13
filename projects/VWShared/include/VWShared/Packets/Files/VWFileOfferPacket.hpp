#pragma once

#include <VWShared/Files/FileKind.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// A player has a file for the world. The answer is a VWFileAnswerPacket.
class VWFileOfferPacket : public IVWTcpPacket<VWFileOfferPacket> {
public:
    static constexpr PacketId kId = PacketId::FileOffer;

    VWFileOfferPacket(const Sha256::Digest& hash, std::uint32_t size, files::FileKind kind)
        : hash_(hash), size_(size), kind_(kind) {}

    [[nodiscard]] const Sha256::Digest& hash() const { return hash_; }
    [[nodiscard]] std::uint32_t size() const { return size_; }
    [[nodiscard]] files::FileKind kind() const { return kind_; }

private:
    friend class IVWPacket<VWFileOfferPacket>;

    [[nodiscard]] static std::optional<VWFileOfferPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    Sha256::Digest hash_;
    std::uint32_t size_;
    files::FileKind kind_;
};

}  // namespace vw::packets
