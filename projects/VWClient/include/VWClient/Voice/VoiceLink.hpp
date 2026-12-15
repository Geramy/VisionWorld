#pragma once

#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>

#include <VWShared/Core/Ids.hpp>
#include <VWVoice/Microphone/PrivateMicrophone.hpp>

#include <atomic>
#include <mutex>
#include <string>

namespace vw::client {

/// Between the player, who presses a button, and the desks that look after voices.
struct VoiceLink {
    voice::PrivateMicrophone private_mic;
    std::atomic<PlayerId> own_bot{};
    std::atomic<PlayerId> requested_bot{};
    std::atomic<PlayerId> fresh_bot{};
    std::atomic<bool> lemon_active{false};
#ifdef VW_DEVELOPMENT
    std::atomic<bool> lemon_message_shown{false};
    std::atomic<bool> lemon_message_dismiss{false};
#endif
    struct LemonFace { PlayerId bot{}; unsigned int expression = 0; float level = 0.0F; };
    LatestValue<LemonFace> lemon_face;
    std::atomic<bool> private_mic_ready{false};
    std::atomic<bool> private_mic_failed{false};

    /// The player wants to try out how voices sound; see voice::VoiceTrial.
    std::atomic<bool> wants_trial{false};
    /// While it lasts, all other voices are silent.
    std::atomic<bool> is_trying{false};
    /// Held by the desk that uses the sound device.
    std::mutex device;

    /// The player pressed the button of the microphone, which many may do.
    std::atomic<bool> was_pressed{false};
    /// The headset was taken off, or the app is out of sight. The microphone goes off then.
    std::atomic<bool> has_left{false};
    /// Others can hear the player.
    std::atomic<bool> is_microphone_on{false};
    /// The player wants it on, and it is not open yet, or the system took it for a while.
    std::atomic<bool> is_microphone_coming{false};
    /// How loud it is, from 0 to 1.
    std::atomic<float> loudness{0.0F};
    /// What to tell the player. Only the desk of the voices posts, and only the main thread
    /// takes.
    Mailbox<std::string, 4> notices;
};

}  // namespace vw::client
