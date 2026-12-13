#pragma once

#include <VWShared/Core/TickClock.hpp>
#include <VWVoice/Exchange/SampleRing.hpp>
#include <VWVoice/People/Conversation.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// Plays a row of tones in place of the microphone, to see without anybody speaking that
/// others hear one. The real microphone then stays unused. Launch argument of development
/// builds: -ScriptedVoice and the seconds of silence between two rows.
class ScriptedMicrophone {
public:
    ScriptedMicrophone();

    [[nodiscard]] bool is_used() const { return !sound_.empty(); }
    /// True once, when there is somebody to hear it.
    [[nodiscard]] bool presses(bool has_neighbours);

    /// Call it often, on the one thread that then writes to `microphone`.
    void speak(voice::SampleRing& microphone, TimePoint now);
    /// Writes into the log how much went out and how loud others were, and never what.
    void note(const voice::Conversation& others, std::uint64_t packets_spoken, TimePoint now);

private:
    /// One row of tones and the silence after it.
    std::vector<float> sound_;
    bool has_pressed_ = false;
    std::size_t next_ = 0;
    TimePoint spoken_until_{};
    float loudest_ = 0.0F;
    TimePoint next_note_{};
};

}  // namespace vw::client
