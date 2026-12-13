#pragma once

#include <VWShared/Files/FileKind.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// What becomes of a file that was offered or asked for.
class VWFileAnswerPacket : public IVWTcpPacket<VWFileAnswerPacket> {
public:
    static constexpr PacketId kId = PacketId::FileAnswer;

    VWFileAnswerPacket(const Sha256::Digest& hash, files::FileState state, std::uint32_t from = 0)
        : hash_(hash), state_(state), from_(from) {}

    [[nodiscard]] const Sha256::Digest& hash() const { return hash_; }
    [[nodiscard]] files::FileState state() const { return state_; }
    /// For `Wanted`: where the next piece begins.
    [[nodiscard]] std::uint32_t from() const { return from_; }

private:
    friend class IVWPacket<VWFileAnswerPacket>;

    [[nodiscard]] static std::optional<VWFileAnswerPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    Sha256::Digest hash_;
    files::FileState state_;
    std::uint32_t from_;
};

}  // namespace vw::packets
