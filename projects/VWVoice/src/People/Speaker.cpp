#include <VWVoice/People/Speaker.hpp>

#include <VWVoice/Codec/Loudness.hpp>

#include <algorithm>
#include <chrono>

namespace vw::voice {
namespace {

Duration length_of(std::size_t samples) {
    return std::chrono::nanoseconds{samples * 1'000'000'000 / kSampleRate};
}

}  // namespace

void Speaker::hear(const packets::VWVoicePacket& packet, TimePoint now) {
    // When nobody plays the voice, what does not fit is lost.
    static_cast<void>(inbox_.post(ReceivedStep{packet, now, person_}));
}

void Speaker::play(std::span<float> out, TimePoint now) {
    std::size_t done = 0;
    while (done < out.size()) {
        if (played_ == kStepSamples) {
            make_step(now + length_of(done));
            played_ = 0;
        }
        const auto count = std::min(out.size() - done, kStepSamples - played_);
        std::copy_n(step_.begin() + static_cast<std::ptrdiff_t>(played_), count,
                    out.begin() + static_cast<std::ptrdiff_t>(done));
        done += count;
        played_ += count;
    }
}

void Speaker::make_step(TimePoint now) {
    while (const auto packet = inbox_.take()) {
        buffer_.put(*packet);
    }
    const auto next = buffer_.take(now);
    if (next.begins) {
        decoder_.reset();
    }
    using Kind = JitterBuffer::Next::Kind;
    switch (next.kind) {
        case Kind::Silence: step_.fill(0.0F); break;
        case Kind::Sound: decoder_.decode(next.packet->sound(), step_); break;
        case Kind::Merge: merge(next.packet->sound(), next.after->sound()); break;
        case Kind::Recover: decoder_.recover(next.after->sound(), step_); break;
        case Kind::Conceal: decoder_.conceal(step_); break;
    }
    loudness_.store(loudness_of(step_), std::memory_order_relaxed);
}

void Speaker::merge(ByteView packet, ByteView after) {
    StepSound second;
    decoder_.decode(packet, step_);
    decoder_.decode(after, second);
    for (std::size_t i = 0; i < kStepSamples; ++i) {
        const auto share = static_cast<float>(i) / static_cast<float>(kStepSamples);
        step_[i] += share * (second[i] - step_[i]);
    }
}

}  // namespace vw::voice
