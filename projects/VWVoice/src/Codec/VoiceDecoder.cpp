#include <VWVoice/Codec/VoiceDecoder.hpp>

#include <opus.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace vw::voice {

VoiceDecoder::VoiceDecoder() {
    int error = OPUS_OK;
    decoder_.reset(opus_decoder_create(static_cast<opus_int32>(kSampleRate), 1, &error));
    if (error != OPUS_OK) {
        throw std::runtime_error("the voice decoder does not start");
    }
}

void VoiceDecoder::Free::operator()(OpusDecoder* decoder) const {
    opus_decoder_destroy(decoder);
}

void VoiceDecoder::reset() { opus_decoder_ctl(decoder_.get(), OPUS_RESET_STATE); }

void VoiceDecoder::run(ByteView packet, Output out, bool wants_previous) {
    const auto count = opus_decode_float(
        decoder_.get(),
        packet.empty() ? nullptr : reinterpret_cast<const unsigned char*>(packet.data()),
        static_cast<opus_int32>(packet.size()), out.data(), static_cast<int>(out.size()),
        wants_previous ? 1 : 0);
    const auto made = static_cast<std::size_t>(std::max(count, 0));
    std::fill(out.begin() + static_cast<std::ptrdiff_t>(std::min(made, out.size())), out.end(),
              0.0F);
    for (auto& sample : out) {
        sample = std::isfinite(sample) ? std::clamp(sample, -1.0F, 1.0F) : 0.0F;
    }
}

}  // namespace vw::voice
