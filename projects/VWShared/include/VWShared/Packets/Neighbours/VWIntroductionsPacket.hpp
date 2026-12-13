#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace vw::packets {

/// Tells a device which others it may exchange packets with directly from now on, in place
/// of all earlier ones. Transports deal with it, and only if their network can join two
/// devices. Worth nothing until the signature is checked.
class VWIntroductionsPacket : public IVWTcpPacket<VWIntroductionsPacket> {
public:
    static constexpr PacketId kId = PacketId::Introductions;
    static constexpr std::size_t kMaxLetterBytes = 8 * 1024;

    using Signature = std::array<std::uint8_t, 64>;

    VWIntroductionsPacket(ByteBuffer letter, const Signature& signature)
        : letter_(std::move(letter)), signature_(signature) {}

    [[nodiscard]] const ByteBuffer& letter() const { return letter_; }
    [[nodiscard]] const Signature& signature() const { return signature_; }

private:
    friend class IVWPacket<VWIntroductionsPacket>;

    [[nodiscard]] static std::optional<VWIntroductionsPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    ByteBuffer letter_;
    Signature signature_;
};

}  // namespace vw::packets
