#include <VWVoice/Trial/SpokenSentence.hpp>

#include <VWVoice/Codec/Loudness.hpp>
#include <VWVoice/Codec/VoiceDecoder.hpp>

#include <algorithm>
#include <bit>
#include <utility>

namespace vw::voice {
namespace {

/// Louder than a quiet room. Speech close by is at about 0.1.
constexpr float kSpeech = 0.012F;
/// Kept before and after the words, so that no sound is cut off.
constexpr std::size_t kMargin = 8;
constexpr std::size_t kMostSteps = SpokenSentence::kLongest / kStep;

}  // namespace

void SpokenSentence::add(std::span<const float> sound) {
    while (!sound.empty() && !has_ended()) {
        const auto next = sound.first(std::min(sound.size(), kStepSamples - waiting_.size()));
        waiting_.insert(waiting_.end(), next.begin(), next.end());
        sound = sound.subspan(next.size());
        if (waiting_.size() == kStepSamples) {
            add_step(std::span<const float, kStepSamples>{waiting_});
            waiting_.clear();
        }
    }
}

void SpokenSentence::add_step(std::span<const float, kStepSamples> sound) {
    loudness_ = loudness_of(sound);
    steps_.push_back(encoder_.encode(sound));
    const bool loud = loudness_ > kSpeech;
    if (end_ == End::PauseAfterSpeech && !has_begun()) {
        recent_ <<= 1;
        recent_.set(0, loud);
        if (recent_.count() < 5) {
            return;
        }
        // Keep the start of the first syllable as well as the usual leading margin.
        first_ = steps_.size() - static_cast<std::size_t>(std::bit_width(recent_.to_ulong()));
    }
    if (loud) {
        last_ = steps_.size() - 1;
        first_ = first_.value_or(last_);
    }
}

bool SpokenSentence::has_ended() const {
    return (steps_.size() >= kMostSteps && (end_ == End::TrialLimit || !has_begun())) ||
           (has_begun() && steps_.size() - last_ > static_cast<std::size_t>(kPause / kStep));
}

std::vector<float> SpokenSentence::take_as_heard() {
    std::vector<float> heard;
    if (first_) {
        const auto begin = *first_ - std::min(*first_, kMargin);
        const auto end = std::min(last_ + kMargin + 1, steps_.size());
        VoiceDecoder decoder;
        heard.reserve((end - begin) * kStepSamples);
        for (const auto& step : std::span{steps_}.subspan(begin, end - begin)) {
            StepSound sound{};
            if (step) {
                decoder.decode(*step, sound);
            }
            heard.insert(heard.end(), sound.begin(), sound.end());
        }
    }
    *this = SpokenSentence{end_};
    return heard;
}

}  // namespace vw::voice
