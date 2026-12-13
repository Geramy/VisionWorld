#include <VWShared/Packets/Voice/VWVoiceStatePacket.hpp>

#include <VWSchemas/voice/VoiceState_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Neighbours/PlayerList.hpp>

namespace vw::packets {

using Head = StructPayload<wire::VoiceState>;

std::optional<VWVoiceStatePacket> VWVoiceStatePacket::do_parse(ByteView payload) {
    const auto head = Head::read_front(payload);
    if (!head || head->is_microphone_on() > 1 || head->takes_voices() > 1) {
        return std::nullopt;
    }
    const auto muted = PlayerList::read(payload.subspan(sizeof(wire::VoiceState)));
    if (!muted) {
        return std::nullopt;
    }
    return VWVoiceStatePacket{{.is_microphone_on = head->is_microphone_on() == 1,
                               .takes_voices = head->takes_voices() == 1,
                               .muted = {muted->begin(), muted->end()}}};
}

void VWVoiceStatePacket::do_write(ByteBuffer& out) const {
    Head::append(wire::VoiceState{static_cast<std::uint8_t>(state_.is_microphone_on),
                                  static_cast<std::uint8_t>(state_.takes_voices)},
                 out);
    PlayerList::append(state_.muted, out);
}

}  // namespace vw::packets
