#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWVoice/Codec/Sound.hpp>

#include <memory>
#include <span>

struct OpusDecoder;

namespace vw::voice {

/// Unpacks one person's speech. Every call makes one step of sound and takes no memory, so
/// the thread that plays sound may call it. The bytes may come from anybody.
class VoiceDecoder {
public:
    using Output = std::span<float, kStepSamples>;

    /// Throws std::runtime_error when Opus cannot start.
    VoiceDecoder();

    void decode(ByteView packet, Output out) { run(packet, out, false); }
    /// Makes up for a lost packet with what the one after it says about it.
    void recover(ByteView next_packet, Output out) { run(next_packet, out, true); }
    /// Carries the sound on, fading, when nothing is known.
    void conceal(Output out) { run({}, out, false); }

    /// For somebody else's voice, or the same one after a break.
    void reset();

private:
    struct Free {
        void operator()(OpusDecoder* decoder) const;
    };

    void run(ByteView packet, Output out, bool wants_previous);

    std::unique_ptr<OpusDecoder, Free> decoder_;
};

}  // namespace vw::voice
