#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWVoicePacket> VWVoicePacket::do_parse(ByteView payload) {
    const auto frame = StructPayload<wire::VoiceFrame>::read_front(payload);
    if (!frame || frame->begins() > 1) {
        return std::nullopt;
    }
    const auto sound = payload.subspan(sizeof(wire::VoiceFrame));
    if (sound.empty() || sound.size() > kMaxSoundBytes) {
        return std::nullopt;
    }
    return VWVoicePacket{*frame, ByteBuffer{sound.begin(), sound.end()}};
}

void VWVoicePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::VoiceFrame>::append(frame_, out);
    out.insert(out.end(), sound_.begin(), sound_.end());
}

}  // namespace vw::packets
