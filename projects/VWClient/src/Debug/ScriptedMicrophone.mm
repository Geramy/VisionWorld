#include <VWClient/Debug/ScriptedMicrophone.hpp>

#include <VWClient/App/LaunchSetting.hpp>
#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Voice/TrialSpeech.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <span>
#include <utility>

namespace vw::client {
namespace {

using namespace std::chrono_literals;

constexpr auto kPiece = std::size_t{voice::kSampleRate} / 100;
constexpr auto kPieceLasts = 10ms;
/// After a longer break the rest is left out instead of said all at once.
constexpr auto kLongestBreak = 200ms;
constexpr auto kBetweenNotes = 5s;

}  // namespace

ScriptedMicrophone::ScriptedMicrophone() {
    const auto pause = std::atof(LaunchSetting::text("ScriptedVoice", "0").c_str());
    if (pause <= 0.0) {
        return;
    }
    for (auto& sentence : TrialSpeech::tones()) {
        if (!sentence.empty()) {
            sound_ = std::move(sentence);
        }
    }
    sound_.resize(sound_.size() + static_cast<std::size_t>(pause * voice::kSampleRate));
    sound_.resize(sound_.size() / kPiece * kPiece);
}

bool ScriptedMicrophone::presses(bool has_neighbours) {
    return is_used() && has_neighbours && !std::exchange(has_pressed_, true);
}

void ScriptedMicrophone::speak(voice::SampleRing& microphone, TimePoint now) {
    if (!is_used()) {
        return;
    }
    spoken_until_ = std::max(spoken_until_, now - kLongestBreak);
    for (; spoken_until_ < now; spoken_until_ += kPieceLasts) {
        microphone.write(std::span{sound_}.subspan(next_, kPiece));
        next_ = (next_ + kPiece) % sound_.size();
    }
}

void ScriptedMicrophone::note(const voice::Conversation& others, std::uint64_t packets_spoken,
                              TimePoint now) {
    if (!is_used()) {
        return;
    }
    int people = 0;
    for (std::size_t seat = 0; seat < voice::Conversation::kSeats; ++seat) {
        if (const auto player = others.at(seat)) {
            ++people;
            loudest_ = std::max(loudest_, others.loudness_of(*player));
        }
    }
    if (now < next_note_) {
        return;
    }
    next_note_ = now + kBetweenNotes;
    StartupLog::write(
        std::format("Scripted voice: {} near, {} packets spoken, others at most {:.3f} loud",
                    people, packets_spoken, std::exchange(loudest_, 0.0F)));
}

}  // namespace vw::client
