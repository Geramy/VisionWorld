#pragma once

#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::packets {

/// The next part of a file, in either direction.
class VWFilePiecePacket : public IVWTcpPacket<VWFilePiecePacket> {
public:
    static constexpr PacketId kId = PacketId::FilePiece;
    /// So short that a voice or a step of the world never waits long behind it.
    static constexpr std::size_t kMaxBytes = std::size_t{16} * 1024;

    /// What follows from `from` on in the file, as much as one packet takes.
    [[nodiscard]] static VWFilePiecePacket of(const Sha256::Digest& hash, ByteView file, std::uint32_t from);

    VWFilePiecePacket(const Sha256::Digest& hash, std::uint32_t from, ByteBuffer bytes);

    [[nodiscard]] const Sha256::Digest& hash() const { return hash_; }
    [[nodiscard]] std::uint32_t from() const { return from_; }
    [[nodiscard]] ByteView bytes() const { return bytes_; }

private:
    friend class IVWPacket<VWFilePiecePacket>;

    [[nodiscard]] static std::optional<VWFilePiecePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    Sha256::Digest hash_;
    std::uint32_t from_;
    ByteBuffer bytes_;
};

}  // namespace vw::packets
