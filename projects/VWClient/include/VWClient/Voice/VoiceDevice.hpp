#pragma once

#import <AVFAudio/AVFAudio.h>

#include <VWVoice/Microphone/MicrophoneSwitch.hpp>
#include <VWVoice/People/Conversation.hpp>
#include <VWVoice/People/HeardPlaces.hpp>

#include <array>
#include <cstddef>
#include <functional>
#include <span>
#include <string>

namespace vw::client {

/// The loudspeakers and the microphone of the headset. Every voice comes from its own place
/// in the room. The system takes out of the microphone's sound what the loudspeakers play.
/// All functions are for one thread; starting may take a second.
class VoiceDevice {
public:
    static constexpr std::size_t kSeats = voice::Conversation::kSeats;

    /// The system calls both on a thread of its own that must never wait.
    struct Calls {
        /// Fills in what the person in a seat says next.
        std::function<void(std::size_t seat, std::span<float> out)> play;
        /// Takes what the microphone heard, at voice::kSampleRate.
        std::function<void(std::span<const float> sound)> hear;
        /// The player speaks although set_deaf() is on. On any thread.
        std::function<void()> spoke_while_deaf = [] {};
    };

    explicit VoiceDevice(Calls calls);
    ~VoiceDevice();

    VoiceDevice(const VoiceDevice&) = delete;
    VoiceDevice& operator=(const VoiceDevice&) = delete;

    [[nodiscard]] static voice::MicrophoneSwitch::Permission microphone_permission();
    /// Asks the player for the microphone, if they were not asked before. `answer` comes on
    /// any thread.
    static void ask_for_microphone(std::function<void(bool is_allowed)> answer);

    /// Starts anew when it was running. Without the microphone nothing can be heard by it,
    /// and the system shows no sign for it. Returns what went wrong, or nothing.
    std::string start(bool with_microphone);
    void stop();
    /// False also after the system has stopped it, for example for a phone call or because
    /// the headset was taken off.
    [[nodiscard]] bool is_running() const;

    /// Whether the system throws away what the microphone hears.
    void set_deaf(bool is_deaf);
    /// Switches echo cancellation off, only to measure how much it does.
    void set_bare(bool is_bare);

    /// Plays voice::Chime. Does nothing while it is not running.
    void chime(bool rises);

    void place(const voice::HeardPlaces& places);

    /// What the system gave us: rates, channels and delays.
    [[nodiscard]] std::string in_words() const;

private:
    void build(bool with_microphone);
    void add_microphone();
    void add_voices();

    Calls calls_;
    AVAudioEngine* engine_ = nil;
    AVAudioEnvironmentNode* room_ = nil;
    std::array<AVAudioSourceNode*, kSeats> voices_{};
    AVAudioPlayerNode* bell_ = nil;
    bool has_microphone_ = false;
};

}  // namespace vw::client
