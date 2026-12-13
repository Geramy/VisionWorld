#pragma once

#include <VWClient/Debug/ScriptedSpeech.hpp>
#include <VWClientCore/Speech/SpeechBoard.hpp>

#include <chrono>
#include <span>
#include <utility>
#include <vector>

namespace vw::client {

/// What the people nearby say, from the server or from a script.
class PeopleTalk {
public:
    /// `remarks` are new since the last call.
    void update(std::vector<Remark> remarks, std::span<const AvatarPose> people, float seconds) {
        script_.add_to(remarks, people, seconds);
        board_.update(std::move(remarks), std::chrono::steady_clock::now());
    }

    [[nodiscard]] SpeechBoard& board() { return board_; }

private:
    ScriptedSpeech script_;
    SpeechBoard board_;
};

}  // namespace vw::client
