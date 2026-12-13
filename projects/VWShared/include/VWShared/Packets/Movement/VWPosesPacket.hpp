#pragma once

#include <VWSchemas/movement/Poses_generated.h>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::packets {

/// How some of the people near one player hold their heads and hands, as the server heard it
/// from them in VWPosePacket. Nobody is in it whom the player blocked, or who blocked them.
class VWPosesPacket : public IVWUdpPacket<VWPosesPacket> {
public:
    static constexpr PacketId kId = PacketId::Poses;
    static constexpr std::size_t kMaxPoses =
        (kMaxUnreliableFrameBytes - 1 - sizeof(wire::PosesHeader)) / sizeof(wire::CoarsePose);

    /// `poses` beyond kMaxPoses are left out, so put the important ones first.
    VWPosesPacket(std::uint32_t server_tick, std::vector<wire::CoarsePose> poses);

    [[nodiscard]] std::uint32_t server_tick() const { return server_tick_; }
    [[nodiscard]] const std::vector<wire::CoarsePose>& poses() const { return poses_; }

private:
    friend class IVWPacket<VWPosesPacket>;

    [[nodiscard]] static std::optional<VWPosesPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t server_tick_;
    std::vector<wire::CoarsePose> poses_;
};

}  // namespace vw::packets
