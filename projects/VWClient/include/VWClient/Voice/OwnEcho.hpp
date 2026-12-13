#pragma once

#include <VWClient/Voice/VoiceDevice.hpp>
#include <VWClient/Voice/VoiceLink.hpp>
#include <VWVoice/Exchange/SampleRing.hpp>
#include <VWVoice/Microphone/SoundKeeper.hpp>

#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

namespace vw::client {

/// Lets somebody who is not in the world say one sentence and then hear it once, the way
/// others would. The microphone is on only while it listens. The sentence stays in memory,
/// and not beyond that.
class OwnEcho {
public:
    enum class State : std::uint8_t { Off, Asking, Listening, Playing, Heard, NothingHeard, Refused, Failed };

    explicit OwnEcho(std::shared_ptr<VoiceLink> link);

    /// Begins anew. Stops what is going on.
    void start();
    /// The microphone goes off, and the sentence is forgotten.
    void stop();

    [[nodiscard]] State state() const { return state_; }
    /// Of the player or of their echo, from 0 to 1.
    [[nodiscard]] float loudness() const { return loudness_; }

private:
    void run(const std::stop_token& stop);
    [[nodiscard]] static bool may_listen(const std::stop_token& stop);
    /// Returns what they said.
    [[nodiscard]] std::vector<float> listen(const std::stop_token& stop);
    void play(const std::stop_token& stop);
    [[nodiscard]] bool start_device(bool with_microphone);
    /// Call it often while the device is needed. False once it is of no use any more.
    [[nodiscard]] bool tend_device();
    /// On the system's own thread.
    void fill(std::size_t seat, std::span<float> out);

    std::shared_ptr<VoiceLink> link_;
    std::atomic<State> state_{State::Off};
    std::atomic<float> loudness_{0.0F};
    std::unique_ptr<voice::SampleRing> heard_;
    /// Changed only while the device is off.
    std::vector<float> echo_;
    std::atomic<std::size_t> played_{0};
    VoiceDevice device_;
    voice::SoundKeeper<VoiceDevice> keeper_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
