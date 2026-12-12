#pragma once

#include <VWShared/Land/Refusal.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

#include <cstdint>
#include <optional>

namespace vw::packets {

/// What became of a VWLandRequestPacket or a VWGroupRequestPacket.
class VWLandAnswerPacket : public IVWTcpPacket<VWLandAnswerPacket> {
public:
    static constexpr PacketId kId = PacketId::LandAnswer;

    /// It is done and stored. `made` is the id of the new city, parcel or group, or 0.
    [[nodiscard]] static VWLandAnswerPacket done(std::uint32_t request, std::uint64_t made) {
        return VWLandAnswerPacket{request, std::nullopt, made};
    }
    /// Nothing changed.
    [[nodiscard]] static VWLandAnswerPacket refused(std::uint32_t request, land::Refusal why) {
        return VWLandAnswerPacket{request, why, 0};
    }

    [[nodiscard]] std::uint32_t request() const { return request_; }
    /// Empty when it is done.
    [[nodiscard]] std::optional<land::Refusal> refusal() const { return refusal_; }
    [[nodiscard]] std::uint64_t made() const { return made_; }

private:
    friend class IVWPacket<VWLandAnswerPacket>;

    VWLandAnswerPacket(std::uint32_t request, std::optional<land::Refusal> refusal,
                       std::uint64_t made)
        : request_(request), refusal_(refusal), made_(made) {}

    [[nodiscard]] static std::optional<VWLandAnswerPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t request_;
    std::optional<land::Refusal> refusal_;
    std::uint64_t made_;
};

}  // namespace vw::packets
