#include <VWVoice/Codec/VoiceEncoder.hpp>

#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <opus.h>

#include <stdexcept>

namespace vw::voice {
namespace {

/// How much loss each packet prepares for: it then carries a rough copy of the one before.
constexpr int kExpectedLossPercent = 10;

}  // namespace

VoiceEncoder::VoiceEncoder() {
    int error = OPUS_OK;
    encoder_.reset(opus_encoder_create(static_cast<opus_int32>(kSampleRate), 1,
                                       OPUS_APPLICATION_VOIP, &error));
    if (error != OPUS_OK ||
        opus_encoder_ctl(encoder_.get(), OPUS_SET_BITRATE(kBitsPerSecond)) != OPUS_OK ||
        opus_encoder_ctl(encoder_.get(), OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE)) != OPUS_OK ||
        opus_encoder_ctl(encoder_.get(), OPUS_SET_DTX(1)) != OPUS_OK ||
        opus_encoder_ctl(encoder_.get(), OPUS_SET_INBAND_FEC(1)) != OPUS_OK ||
        opus_encoder_ctl(encoder_.get(), OPUS_SET_PACKET_LOSS_PERC(kExpectedLossPercent)) !=
            OPUS_OK) {
        throw std::runtime_error("the voice encoder does not start");
    }
}

void VoiceEncoder::Free::operator()(OpusEncoder* encoder) const {
    opus_encoder_destroy(encoder);
}

std::optional<ByteBuffer> VoiceEncoder::encode(std::span<const float, kStepSamples> sound) {
    ByteBuffer packet(packets::VWVoicePacket::kMaxSoundBytes);
    const auto size = opus_encode_float(encoder_.get(), sound.data(), static_cast<int>(sound.size()),
                                        reinterpret_cast<unsigned char*>(packet.data()),
                                        static_cast<opus_int32>(packet.size()));
    // In silence Opus still describes the noise of the room now and then, which nobody
    // needs to hear.
    opus_int32 is_silent = 0;
    opus_encoder_ctl(encoder_.get(), OPUS_GET_IN_DTX(&is_silent));
    if (size <= 0 || is_silent != 0) {
        return std::nullopt;
    }
    packet.resize(static_cast<std::size_t>(size));
    return packet;
}

}  // namespace vw::voice
