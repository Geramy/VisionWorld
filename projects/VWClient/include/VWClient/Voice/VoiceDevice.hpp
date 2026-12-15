#pragma once

#import <AVFAudio/AVFAudio.h>

#include <VWClient/Voice/SoundNotices.hpp>
#include <VWVoice/People/Conversation.hpp>
#include <VWVoice/People/HeardPlaces.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace vw::client {

/// The loudspeakers and the microphone of the headset. Every voice comes from its own place
/// in the room. The system takes out of the microphone's sound what the loudspeakers play.
/// All functions are for one thread; starting may take a second. voice::SoundKeeper brings it
/// back when the system stops it, which happens right after a start too.
class VoiceDevice {
public:
    static constexpr std::size_t kSeats = voice::Conversation::kSeats;

    /// The system calls both on a thread of its own that must never wait.
    struct Calls {
        /// Fills in what the person in a seat says next.
        std::function<void(std::size_t seat, std::span<float> out)> play;
        /// Takes what the microphone heard, at voice::kSampleRate.
        std::function<void(std::span<const float> sound)> hear;
    };

    explicit VoiceDevice(Calls calls);
    ~VoiceDevice();

    VoiceDevice(const VoiceDevice&) = delete;
    VoiceDevice& operator=(const VoiceDevice&) = delete;

    /// Starts anew when it was running. Without the microphone nothing can be heard by it,
    /// and the system shows no sign for it. Returns what went wrong, or nothing.
    std::string start(bool with_microphone);
    /// Goes on after the system has stopped it, with the formats that the system has now.
    std::string resume();
    void stop();
    /// False also after the system has stopped it.
    [[nodiscard]] bool is_running() const;
    /// What came from the microphone since the last start, also silence.
    [[nodiscard]] std::uint64_t samples_heard() const { return *samples_heard_; }
    [[nodiscard]] std::optional<voice::SoundNews> take_news() { return notices_.take(); }

    /// Switches echo cancellation off, only to measure how much it does.
    void set_bare(bool is_bare);

    /// Private speech takes turns. Mac voice processing needs matching input and output formats.
    void private_turn(bool active) { private_turn_ = active; }

    /// Plays voice::Chime. Does nothing while it is not running.
    void chime(bool rises);

    void place(const voice::HeardPlaces& places);

    /// What the system gave us: rates, channels and delays.
    [[nodiscard]] std::string in_words() const;

private:
    /// Returns what went wrong, or nothing.
    template <typename Deed>
    std::string attempt(Deed deed);
    void build(bool with_microphone);
    void stop_engine();
    /// Whether the system's formats are still those that the engine was built for.
    [[nodiscard]] bool fits() const;
    void run_engine();
    void add_microphone();
    void add_voices();

    Calls calls_;
    AVAudioEngine* engine_ = nil;
    AVAudioEnvironmentNode* room_ = nil;
    std::array<AVAudioSourceNode*, kSeats> voices_{};
    AVAudioPlayerNode* bell_ = nil;
    bool has_microphone_ = false;
    /// What the session is open for. Empty while it is closed.
    std::optional<bool> session_has_microphone_;
    voice::HeardPlaces heard_places_;
    bool is_bare_ = false;
    bool private_turn_ = false;
    AVAudioFormat* format_in_ = nil;
    double rate_out_ = 0.0;
    std::shared_ptr<std::atomic<std::uint64_t>> samples_heard_ =
        std::make_shared<std::atomic<std::uint64_t>>(0);
    SoundNotices notices_;
};

}  // namespace vw::client
