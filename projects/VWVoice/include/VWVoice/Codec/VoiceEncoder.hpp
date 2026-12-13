#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWVoice/Codec/Sound.hpp>

#include <memory>
#include <optional>
#include <span>

struct OpusEncoder;

namespace vw::voice {

/// Packs one person's speech, step by step.
class VoiceEncoder {
public:
    static constexpr int kBitsPerSecond = 32'000;

    /// Throws std::runtime_error when Opus cannot start.
    VoiceEncoder();

    /// Empty while the person is silent, when nothing needs to be sent.
    [[nodiscard]] std::optional<ByteBuffer> encode(std::span<const float, kStepSamples> sound);

private:
    struct Free {
        void operator()(OpusEncoder* encoder) const;
    };

    std::unique_ptr<OpusEncoder, Free> encoder_;
};

}  // namespace vw::voice
