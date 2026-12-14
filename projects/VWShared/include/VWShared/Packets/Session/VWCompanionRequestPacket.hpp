#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// Asks the world to place or dismiss the sending player's own companion.
class VWCompanionRequestPacket : public IVWTcpPacket<VWCompanionRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::CompanionRequest;

    explicit VWCompanionRequestPacket(bool spawn) : spawn_(spawn) {}
    [[nodiscard]] bool spawns() const { return spawn_; }

private:
    friend class IVWPacket<VWCompanionRequestPacket>;

    [[nodiscard]] static std::optional<VWCompanionRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    bool spawn_;
};

}  // namespace vw::packets
