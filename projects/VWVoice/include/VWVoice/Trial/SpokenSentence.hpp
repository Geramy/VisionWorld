#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWVoice/Codec/VoiceEncoder.hpp>

#include <bitset>
#include <chrono>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::voice {

/// One sentence of the player's, kept only until they have heard it as others hear them.
class SpokenSentence {
public:
    enum class End { TrialLimit, PauseAfterSpeech };
    explicit SpokenSentence(End end = End::TrialLimit) : end_(end) {}
    static constexpr std::chrono::seconds kLongest{6};
    /// After so much silence they have finished.
    static constexpr std::chrono::milliseconds kPause{1'200};

    /// In any amounts. What comes after has_ended() is not kept.
    void add(std::span<const float> sound);

    [[nodiscard]] bool has_begun() const { return first_.has_value(); }
    [[nodiscard]] bool has_ended() const;
    /// Of the last 20 ms, from 0 to 1.
    [[nodiscard]] float loudness() const { return loudness_; }

    /// Packed and unpacked as on the way to another player, without the silence around it.
    /// Forgets it. Empty when nothing was said.
    [[nodiscard]] std::vector<float> take_as_heard();

private:
    void add_step(std::span<const float, kStepSamples> sound);

    End end_;
    /// A private turn needs 100 ms above the speech threshold within 200 ms.
    std::bitset<10> recent_;
    VoiceEncoder encoder_;
    std::vector<float> waiting_;
    /// Empty in the steps that nobody would get.
    std::vector<std::optional<ByteBuffer>> steps_;
    /// The first and last step in which somebody spoke.
    std::optional<std::size_t> first_;
    std::size_t last_ = 0;
    float loudness_ = 0.0F;
};

}  // namespace vw::voice
