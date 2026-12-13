#pragma once

#include <atomic>

namespace vw::client {

/// What the pages of the menu ask of the voices in the world.
struct VoiceLink {
    /// The player wants to try out how voices sound; see voice::VoiceTrial.
    std::atomic<bool> wants_trial{false};
};

}  // namespace vw::client
