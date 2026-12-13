#pragma once

#include <array>
#include <chrono>
#include <string_view>

namespace vw::voice {

/// One step of a VoiceTrial.
struct TrialPart {
    std::string_view name;
    /// What the partner says and what stands above their head.
    std::string_view words;
    /// After the words.
    std::chrono::seconds pause;
    bool cancels_echo = true;
    /// Whether the partner repeats what the player says.
    bool repeats = false;
};

inline constexpr std::array kTrialParts{
    TrialPart{"quiet", "", std::chrono::seconds{3}},
    TrialPart{"bare",
              "Hello. Please do not speak yet, only listen. My voice should come from my "
              "mouth, also when you turn your head.",
              std::chrono::seconds{1}, false},
    TrialPart{"cancelled",
              "Please stay silent a little longer. Walk one step to the side, and listen "
              "whether my voice stays where I stand.",
              std::chrono::seconds{1}},
    TrialPart{"repeating",
              "Now it is your turn. Say something, and I will repeat it after two seconds. "
              "Please go on until I thank you.",
              std::chrono::seconds{30}, true, true},
    TrialPart{"end", "Thank you. That was all.", std::chrono::seconds{1}},
};

}  // namespace vw::voice
