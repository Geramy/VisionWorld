#pragma once

#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWVoice/Codec/VoiceDecoder.hpp>
#include <VWVoice/Playout/JitterBuffer.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::voice {

/// The voice of another person, from packets to sound.
class Speaker {
public:
    /// Only the thread that receives may call this.
    void hear(const packets::VWVoicePacket& packet, TimePoint now);
    /// From now on it is somebody else who speaks. For the same thread.
    void change_person() { ++person_; }

    /// Fills `out` with what is to be heard from `now` on. Only the thread that plays sound
    /// may call this; it neither waits nor takes memory.
    void play(std::span<float> out, TimePoint now);

    /// How loud the voice is at this moment, from 0 to 1, for a mouth to move by. For any
    /// thread.
    [[nodiscard]] float loudness() const { return loudness_.load(std::memory_order_relaxed); }

    /// Only for the thread that plays sound.
    [[nodiscard]] const PlayoutTally& tally() const { return buffer_.tally(); }

private:
    void make_step(TimePoint now);
    void merge(ByteView packet, ByteView after);

    std::uint32_t person_ = 0;
    client::Mailbox<ReceivedStep, 64> inbox_;
    JitterBuffer buffer_;
    VoiceDecoder decoder_;
    StepSound step_{};
    /// How much of `step_` was played.
    std::size_t played_ = kStepSamples;
    std::atomic<float> loudness_{0.0F};
};

}  // namespace vw::voice
