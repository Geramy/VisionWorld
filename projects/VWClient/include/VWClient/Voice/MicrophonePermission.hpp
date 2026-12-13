#pragma once

#include <VWVoice/Microphone/MicrophoneSwitch.hpp>

#include <functional>

namespace vw::client {

/// Whether the system lets the app use the microphone.
class MicrophonePermission {
public:
    [[nodiscard]] static voice::MicrophoneSwitch::Permission now();
    /// Asks the player, if they were not asked before. `answer` comes on any thread.
    static void ask(std::function<void(bool is_allowed)> answer);
};

}  // namespace vw::client
