#pragma once

#include <optional>
#include <string_view>

namespace vw::voice {

/// Decides whether the microphone is on. It is off until the player presses, at every
/// start, and again after the world or a safe way to it is gone.
class MicrophoneSwitch {
public:
    enum class Permission { NotAsked, Refused, Granted };

    /// How things are.
    struct Moment {
        bool is_in_world = false;
        /// Nobody on the way to the world can listen.
        bool keeps_private = false;
        Permission permission = Permission::NotAsked;
    };

    /// Returns what to tell the player when it cannot be switched on.
    std::optional<std::string_view> press(const Moment& moment);
    /// Call it often.
    void follow(const Moment& moment);
    /// For when the system took the microphone away, as it does with the headset off.
    void switch_off() { is_on_ = waits_for_permission_ = false; }

    [[nodiscard]] bool is_on() const { return is_on_; }
    /// The system is to ask the player for the microphone now.
    [[nodiscard]] bool waits_for_permission() const { return waits_for_permission_; }

private:
    bool is_on_ = false;
    bool waits_for_permission_ = false;
};

}  // namespace vw::voice
