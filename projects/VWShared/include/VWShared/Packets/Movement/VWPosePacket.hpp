#pragma once

#include <VWSchemas/movement/Pose_generated.h>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstdint>

namespace vw::packets {

/// How a player holds their head and hands. Where they stand is not in it: only the
/// server's word counts for that, whoever sends this.
class VWPosePacket : public IVWUdpPacket<VWPosePacket> {
public:
    static constexpr PacketId kId = PacketId::Pose;

    /// `time_ms` is the sender's clock, the same as in VWMovePacket.
    VWPosePacket(std::uint32_t time_ms, const avatar::TrackedBody& body) : time_ms_(time_ms), body_(body) {}

    [[nodiscard]] std::uint32_t time_ms() const { return time_ms_; }
    [[nodiscard]] const avatar::TrackedBody& body() const { return body_; }

private:
    friend class IVWPacket<VWPosePacket>;

    [[nodiscard]] static std::optional<VWPosePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t time_ms_;
    avatar::TrackedBody body_;
};

}  // namespace vw::packets
