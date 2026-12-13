#pragma once

#include <VWShared/Packets/Voice/VWVoicePacket.hpp>
#include <VWVoice/Codec/VoiceEncoder.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace vw::voice {

/// One's own voice, from the sound of the microphone to packets. Make a new one each time
/// the microphone is switched on, with another `stream`.
class Talker {
public:
    explicit Talker(std::uint8_t stream) : stream_(stream) {}

    /// Takes the next sound, any amount of it, and calls `send(packet)` for each step in
    /// which something was said.
    template <std::invocable<const packets::VWVoicePacket&> Send>
    void add(std::span<const float> sound, Send&& send) {
        for (const auto sample : sound) {
            step_[filled_++] = sample;
            if (filled_ == kStepSamples) {
                filled_ = 0;
                if (auto packet = encoder_.encode(step_)) {
                    const wire::VoiceFrame frame{number_, stream_,
                                                 static_cast<std::uint8_t>(was_silent_ ? 1 : 0)};
                    send(packets::VWVoicePacket{frame, std::move(*packet)});
                    was_silent_ = false;
                } else {
                    was_silent_ = true;
                }
                ++number_;
            }
        }
    }

    [[nodiscard]] bool is_speaking() const { return !was_silent_; }

private:
    VoiceEncoder encoder_;
    StepSound step_{};
    std::size_t filled_ = 0;
    std::uint16_t number_ = 0;
    std::uint8_t stream_;
    bool was_silent_ = true;
};

}  // namespace vw::voice
