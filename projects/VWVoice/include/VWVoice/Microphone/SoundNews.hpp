#pragma once

#include <cstdint>
#include <string>

namespace vw::voice {

/// What the system says about the sound device while it is in use.
struct SoundNews {
    enum class Kind : std::uint8_t {
        /// Only for the log.
        Remark,
        /// Another rate or other channels. The device has stopped and may start again at once.
        /// It also comes right after a start, when the device itself caused it.
        Changed,
        /// Something else needs the device, for example a call.
        Interrupted,
        InterruptionOver,
        /// The headset was taken off, or the app is out of sight.
        PlayerGone,
        /// All that was made before is dead.
        Reset
    };

    Kind kind = Kind::Remark;
    /// For the log.
    std::string words;
};

}  // namespace vw::voice
