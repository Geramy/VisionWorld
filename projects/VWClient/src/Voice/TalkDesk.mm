#include <VWClient/Voice/TalkDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClientCore/Options/VoiceOptions.hpp>

#include <chrono>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

/// The microphone stays at hand for a while after it was switched off, so that it is back
/// at once and the player can be told when they speak in vain. Nothing it hears is kept.
constexpr std::chrono::seconds kStaysAtHand{60};
constexpr std::chrono::seconds kTimeBetweenTries{2};

}  // namespace

TalkDesk::TalkDesk(VoiceLink& link, std::shared_ptr<NeighbourLink> neighbours,
                   OptionList& options)
    : link_(link),
      neighbours_(std::move(neighbours)),
      exchange_(ServedPeerLink{neighbours_}),
      device_({.play =
                   [this](std::size_t seat, std::span<float> out) {
                       exchange_.play(seat, out, std::chrono::steady_clock::now());
                   },
               .hear =
                   [this](std::span<const float> sound) { exchange_.microphone().write(sound); },
               .spoke_while_deaf = [this] { spoke_while_off_ = true; }}),
      thread_([this](const std::stop_token& stop) { run(stop); }) {
    VoiceOptions::add(options, neighbours_);
}

void TalkDesk::update(std::span<const AvatarPose> people, const HeadPose& head,
                      const RoomPlacement& room) {
    places_.publish(voice::HeardPlaces::of(exchange_.conversation(), people, head, room));
    metres_.clear();
    for (const auto& person : people) {
        metres_[person.player] =
            std::hypot(person.offset.x() - room.x(), person.offset.z() - room.z());
    }
}

void TalkDesk::run(const std::stop_token& stop) {
    while (!stop.stop_requested()) {
        const auto now = std::chrono::steady_clock::now();
        follow_neighbours();
        follow_player();
        tend_device(now);
        script_.speak(exchange_.microphone(), now);
        exchange_.step(now);
        script_.note(exchange_.conversation(), exchange_.packets_spoken(), now);
        link_.loudness = exchange_.microphone_loudness();
        if (const auto* places = places_.take()) {
            device_.place(*places);
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds{has_neighbours_ || used_for_ != Need::Nothing ? 5 : 50});
    }
    switch_.switch_off();
    tell_all();
    release_device();
}

void TalkDesk::follow_neighbours() {
    if (const auto* players = neighbours_->neighbours.take()) {
        std::vector<net::Neighbour> all;
        for (const auto player : *players) {
            all.push_back({.player = player, .device = {}, .endpoint = {}, .local_endpoints = {}});
        }
        has_neighbours_ = !all.empty();
        exchange_.set_neighbours(std::move(all));
    }
    if (const auto* muted = neighbours_->muted.take()) {
        exchange_.set_muted(*muted);
    }
}

voice::MicrophoneSwitch::Moment TalkDesk::moment() const {
    return {.is_in_world = neighbours_->is_in_world,
            .keeps_private = neighbours_->keeps_private,
            .permission = script_.is_used() ? voice::MicrophoneSwitch::Permission::Granted
                                            : VoiceDevice::microphone_permission()};
}

void TalkDesk::follow_player() {
    const auto was_on = switch_.is_on();
    const auto now = moment();
    if (link_.was_pressed.exchange(false) || script_.presses(has_neighbours_)) {
        if (const auto notice = switch_.press(now)) {
            static_cast<void>(link_.notices.post(std::string{*notice}));
        }
    }
    switch_.follow(now);
    // Once, as the system's question may hang before the player for long.
    if (!std::exchange(has_asked_, switch_.waits_for_permission()) && has_asked_) {
        VoiceDevice::ask_for_microphone([](bool) {});
    }
    if (switch_.is_on() != was_on) {
        switched_off_at_ = std::chrono::steady_clock::now();
        spoke_while_off_ = false;
        tell_all();
        has_hinted_ = false;
        if (used_for_ == Need::Microphone) {
            device_.chime(switch_.is_on());
        }
    }
    if (spoke_while_off_.exchange(false) && !switch_.is_on() && !std::exchange(has_hinted_, true)) {
        static_cast<void>(link_.notices.post("You are muted."));
    }
}

void TalkDesk::tell_all() {
    exchange_.switch_microphone(switch_.is_on());
    device_.set_deaf(!switch_.is_on());
    link_.is_microphone_on = switch_.is_on();
    neighbours_->is_microphone_on = switch_.is_on();
}

TalkDesk::Need TalkDesk::need(TimePoint now) const {
    if (link_.is_trying || !neighbours_->keeps_private) {
        return Need::Nothing;
    }
    const auto was_just_on =
        used_for_ == Need::Microphone && now - switched_off_at_ < kStaysAtHand;
    if (switch_.is_on() || was_just_on) {
        return Need::Microphone;
    }
    return has_neighbours_ ? Need::Loudspeakers : Need::Nothing;
}

void TalkDesk::release_device() {
    device_.stop();
    used_for_ = Need::Nothing;
    if (using_device_.owns_lock()) {
        using_device_.unlock();
    }
}

void TalkDesk::tend_device(TimePoint now) {
    if (used_for_ != Need::Nothing && !device_.is_running()) {
        // A call came, or the headset was taken off.
        StartupLog::write("The system stopped the voices");
        release_device();
        next_try_ = now + kTimeBetweenTries;
        switch_.switch_off();
        tell_all();
    }
    const auto wanted = need(now);
    if (wanted == used_for_ || now < next_try_) {
        return;
    }
    if (wanted == Need::Nothing) {
        release_device();
        return;
    }
    if (!using_device_.owns_lock() && !using_device_.try_lock()) {
        return;
    }
    const auto trouble = device_.start(wanted == Need::Microphone && !script_.is_used());
    StartupLog::write(trouble.empty() ? device_.in_words() : "Voice does not start: " + trouble);
    if (!trouble.empty()) {
        release_device();
        next_try_ = now + kTimeBetweenTries;
        if (switch_.is_on()) {
            switch_.switch_off();
            tell_all();
            static_cast<void>(link_.notices.post("The microphone cannot be used just now."));
        }
        return;
    }
    used_for_ = wanted;
    device_.set_deaf(!switch_.is_on());
    if (switch_.is_on()) {
        device_.chime(true);
    }
}

}  // namespace vw::client
