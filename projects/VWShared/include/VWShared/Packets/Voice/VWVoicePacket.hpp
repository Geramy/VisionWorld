#pragma once

#include <VWSchemas/voice/VoiceFrame_generated.h>
#include <VWShared/Packets/Core/IVWUdpPacket.hpp>

#include <cstddef>
#include <utility>

namespace vw::packets {

/// 20 ms of somebody's voice. It goes from device to device and never to the server.
class VWVoicePacket : public IVWUdpPacket<VWVoicePacket> {
public:
    static constexpr PacketId kId = PacketId::Voice;
    /// Far above what speech needs at the rate we send it.
    static constexpr std::size_t kMaxSoundBytes = 320;

    VWVoicePacket(const wire::VoiceFrame& frame, ByteBuffer sound)
        : frame_(frame), sound_(std::move(sound)) {}

    [[nodiscard]] const wire::VoiceFrame& frame() const { return frame_; }
    /// One Opus packet.
    [[nodiscard]] ByteView sound() const { return sound_; }

private:
    friend class IVWPacket<VWVoicePacket>;

    [[nodiscard]] static std::optional<VWVoicePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    wire::VoiceFrame frame_;
    ByteBuffer sound_;
};

}  // namespace vw::packets
