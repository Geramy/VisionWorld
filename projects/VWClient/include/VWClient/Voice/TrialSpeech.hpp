#pragma once

#include <VWVoice/Trial/VoiceTrial.hpp>

#include <array>
#include <functional>
#include <vector>

namespace vw::client {

/// Has the system read out the sentences of voice::VoiceTrial.
class TrialSpeech {
public:
    using Sentences = std::array<std::vector<float>, voice::kTrialParts.size()>;

    /// Calls `done` on any thread after a second or so, or never on a device that has no
    /// voice to read with.
    static void make(std::function<void(Sentences)> done);

    /// For such a device. Where a sound comes from can be heard all the same.
    [[nodiscard]] static Sentences tones();
};

}  // namespace vw::client
