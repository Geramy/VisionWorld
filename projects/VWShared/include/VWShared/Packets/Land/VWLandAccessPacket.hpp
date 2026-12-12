#pragma once

#include <VWShared/Land/LandAccess.hpp>
#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::packets {

/// What the server says to a VWLandAccessQuestionPacket. Only those who manage the land
/// learn who may do what there.
class VWLandAccessPacket : public IVWTcpPacket<VWLandAccessPacket> {
public:
    static constexpr PacketId kId = PacketId::LandAccess;

    VWLandAccessPacket(std::uint32_t request, land::LandAccess access)
        : request_(request), access_(std::move(access)) {}
    VWLandAccessPacket(std::uint32_t request, land::Refusal refusal)
        : request_(request), refusal_(refusal) {}

    [[nodiscard]] std::uint32_t request() const { return request_; }
    /// Then there is nothing in access().
    [[nodiscard]] std::optional<land::Refusal> refusal() const { return refusal_; }
    [[nodiscard]] const land::LandAccess& access() const { return access_; }

private:
    friend class IVWPacket<VWLandAccessPacket>;

    [[nodiscard]] static std::optional<VWLandAccessPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    std::optional<land::Refusal> refusal_;
    land::LandAccess access_;
};

}  // namespace vw::packets
