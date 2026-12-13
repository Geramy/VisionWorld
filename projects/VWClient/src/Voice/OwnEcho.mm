#include <VWClient/Voice/OwnEcho.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Voice/MicrophonePermission.hpp>
#include <VWVoice/Codec/Loudness.hpp>
#include <VWVoice/Trial/SpokenSentence.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <future>
#include <mutex>
#include <span>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr std::chrono::milliseconds kRest{10};

}  // namespace

OwnEcho::OwnEcho(std::shared_ptr<VoiceLink> link)
    : link_(std::move(link)),
      heard_(std::make_unique<voice::SampleRing>()),
      device_({.play = [this](std::size_t seat, std::span<float> out) { fill(seat, out); },
               .hear = [this](std::span<const float> sound) { heard_->write(sound); }}),
      keeper_(device_, StartupLog::write) {}

void OwnEcho::start() {
    stop();
    state_ = State::Asking;
    thread_ = std::jthread{[this](const std::stop_token& stop) { run(stop); }};
}

void OwnEcho::stop() {
    thread_ = {};
    state_ = State::Off;
    loudness_ = 0.0F;
}

void OwnEcho::run(const std::stop_token& stop) {
    if (!may_listen(stop)) {
        state_ = State::Refused;
        return;
    }
    const std::scoped_lock using_device{link_->device};
    if (start_device(true)) {
        state_ = State::Listening;
        auto said = listen(stop);
        keeper_.stop();
        echo_ = std::move(said);
        if (echo_.empty()) {
            state_ = State::NothingHeard;
        } else if (!stop.stop_requested() && start_device(false)) {
            state_ = State::Playing;
            play(stop);
            state_ = State::Heard;
        }
    }
    keeper_.stop();
    std::ranges::fill(echo_, 0.0F);
    echo_ = {};
    loudness_ = 0.0F;
}

bool OwnEcho::may_listen(const std::stop_token& stop) {
    const auto answer = std::make_shared<std::promise<bool>>();
    auto is_allowed = answer->get_future();
    MicrophonePermission::ask([answer](bool yes) { answer->set_value(yes); });
    while (is_allowed.wait_for(kRest) != std::future_status::ready) {
        if (stop.stop_requested()) {
            return false;
        }
    }
    return is_allowed.get();
}

bool OwnEcho::start_device(bool with_microphone) {
    const auto trouble = keeper_.start(with_microphone);
    if (!trouble.empty()) {
        StartupLog::write("The echo does not start: " + trouble);
        state_ = State::Failed;
        return false;
    }
    StartupLog::write(device_.in_words());
    return true;
}

bool OwnEcho::tend_device() {
    keeper_.tend(std::chrono::steady_clock::now());
    return keeper_.is_wanted();
}

std::vector<float> OwnEcho::listen(const std::stop_token& stop) {
    voice::SpokenSentence sentence;
    std::array<float, voice::kStepSamples> sound{};
    // What was left from the time before.
    while (heard_->read(sound) > 0) {
    }
    while (!sentence.has_ended() && tend_device() && !stop.stop_requested()) {
        while (const auto count = heard_->read(sound)) {
            sentence.add(std::span{sound}.first(count));
        }
        loudness_ = sentence.loudness();
        std::this_thread::sleep_for(kRest);
    }
    return stop.stop_requested() ? std::vector<float>{} : sentence.take_as_heard();
}

void OwnEcho::play(const std::stop_token& stop) {
    played_ = 0;
    // Right before the player, where somebody stands who talks to them.
    voice::HeardPlaces places;
    places.voices[0] = {.mouth = {0.0F, 0.0F, -1.0F}, .gain = 1.0F};
    device_.place(places);
    while (played_ < echo_.size() && tend_device() && !stop.stop_requested()) {
        const auto from = std::min(played_.load(), echo_.size());
        loudness_ = voice::loudness_of(
            std::span{echo_}.subspan(from, std::min(voice::kStepSamples, echo_.size() - from)));
        std::this_thread::sleep_for(kRest);
    }
}

void OwnEcho::fill(std::size_t seat, std::span<float> out) {
    std::ranges::fill(out, 0.0F);
    if (seat == 0) {
        const auto from = std::min(played_.load(), echo_.size());
        const auto count = std::min(out.size(), echo_.size() - from);
        std::ranges::copy(std::span{echo_}.subspan(from, count), out.begin());
        played_ = from + count;
    }
}

}  // namespace vw::client
