#include <VWClient/Voice/TalkDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Voice/MicrophonePermission.hpp>
#include <VWClientCore/Options/VoiceOptions.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr std::chrono::seconds kChimeLasts{1};
constexpr std::chrono::seconds kTimeBetweenTries{2};
constexpr std::string_view kNoMicrophone = "The microphone cannot be used just now.";

}  // namespace

TalkDesk::TalkDesk(VoiceLink& link, std::shared_ptr<NeighbourLink> neighbours,
                   OptionList& options)
    : link_(link),
      neighbours_(std::move(neighbours)),
      exchange_(ServedPeerLink{neighbours_}),
      device_({.play =
                   [this](std::size_t seat, std::span<float> out) {
                       exchange_.play(seat, out, std::chrono::steady_clock::now());
                       if (link_.private_mic.route == voice::PrivateMicrophone::Route::Listen) {
                           std::ranges::fill(out, 0.0F);
                       }
                   },
               .hear = [this](std::span<const float> sound) { link_.private_mic.hear(exchange_.microphone(), sound); }}),
      keeper_(device_, StartupLog::write),
      thread_([this](const std::stop_token& stop) { run(stop); }) {
    VoiceOptions::add(options, neighbours_);
    options.add(Ability::Companion, {
        .id = "lemon-conversation", .name = "Start Conversation", .symbol = "waveform",
        .place = OptionPlace::First,
        .applies = [&link](const Target& target) {
            return target.companion == CompanionRole::Own && target.player == link.own_bot.load();
        },
        .act = [&link](const Target& target) { link.requested_bot = target.player; }});
}

void TalkDesk::update(std::span<const AvatarPose> people, const HeadPose& head,
                      const RoomPlacement& room) {
    const auto bot = std::ranges::find(people, CompanionRole::Own, &AvatarPose::companion);
    if (const auto next = bot != people.end() ? bot->player : PlayerId{}; link_.own_bot.exchange(next) != next) { link_.lemon_expression = 0; }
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
        link_.private_mic.resume_world([this] { release_device(); });
        follow_neighbours();
        follow_player(now);
        tend_device(now);
        chime();
        if (link_.private_mic.route == voice::PrivateMicrophone::Route::World) {
            script_.speak(exchange_.microphone(), now);
        }
        exchange_.step(now);
        script_.note(exchange_.conversation(), exchange_.packets_spoken(), now);
        tell_player(now);
        if (const auto* places = places_.take()) {
            device_.place(*places);
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds{has_neighbours_ || used_for_ != Need::Nothing ? 5 : 50});
    }
    link_.own_bot = PlayerId{};
    link_.requested_bot = PlayerId{};
    switch_.switch_off();
    tell_all();
    link_.is_microphone_on = link_.is_microphone_coming = false;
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
                                            : MicrophonePermission::now()};
}

void TalkDesk::press(const voice::MicrophoneSwitch::Moment& moment, TimePoint now) {
    if (const auto notice = switch_.press(moment)) {
        StartupLog::write("The microphone was pressed and cannot be switched on");
        static_cast<void>(link_.notices.post(std::string{*notice}));
    } else {
        log_.press(switch_.is_on() || switch_.waits_for_permission(), now);
    }
}

void TalkDesk::follow_player(TimePoint now) {
    const auto was_on = switch_.is_on();
    const auto situation = moment();
    if (link_.has_left.exchange(false)) {
        link_.own_bot = PlayerId{};
        link_.requested_bot = PlayerId{};
        link_.private_mic_failed = true;
        StartupLog::write("The player has left, so the microphone goes off");
        switch_.switch_off();
    }
    if (link_.was_pressed.exchange(false) || script_.presses(has_neighbours_)) {
        if (link_.private_mic.route == voice::PrivateMicrophone::Route::World) {
            press(situation, now);
        }
    }
    switch_.follow(situation);
    if (!std::exchange(has_asked_, switch_.waits_for_permission()) && has_asked_) {
        MicrophonePermission::ask([](bool) {});
    }
    if (switch_.is_on() != was_on) {
        tell_all();
    }
}

void TalkDesk::tell_all() {
    exchange_.switch_microphone(switch_.is_on());
    neighbours_->is_microphone_on = switch_.is_on();
}

void TalkDesk::tell_player(TimePoint now) {
    const bool is_open =
        switch_.is_on() && used_for_ == Need::Microphone && keeper_.is_ready();
    const bool private_turn = link_.private_mic.route != voice::PrivateMicrophone::Route::World;
    link_.private_mic_ready = private_turn && used_for_ == Need::Microphone && keeper_.is_ready();
    link_.is_microphone_on = !private_turn && is_open;
    link_.is_microphone_coming = switch_.is_on() && !is_open;
    link_.loudness = is_open ? exchange_.microphone_loudness() : 0.0F;
    log_.note(is_open, link_.loudness, exchange_.packets_spoken(), now);
}

TalkDesk::Need TalkDesk::need(TimePoint now) const {
    if (link_.private_mic.route != voice::PrivateMicrophone::Route::World) {
        return neighbours_->is_in_world && link_.own_bot != PlayerId{} &&
               MicrophonePermission::now() == voice::MicrophoneSwitch::Permission::Granted
                   ? Need::Microphone : Need::Nothing;
    }
    if (link_.is_trying || !neighbours_->keeps_private) {
        return Need::Nothing;
    }
    if (switch_.is_on()) {
        return Need::Microphone;
    }
    const auto was_just_on = used_for_ == Need::Microphone || now < chimes_until_;
    return has_neighbours_ || was_just_on ? Need::Loudspeakers : Need::Nothing;
}

void TalkDesk::release_device() {
    keeper_.stop();
    used_for_ = Need::Nothing;
    has_chimed_ = false;
    if (using_device_.owns_lock()) {
        using_device_.unlock();
    }
}

void TalkDesk::lose_device(TimePoint now) {
    const bool private_turn = link_.private_mic.route != voice::PrivateMicrophone::Route::World;
    if (private_turn) {
        link_.private_mic_failed = true;
        link_.private_mic.route = voice::PrivateMicrophone::Route::Quiet;
    }
    release_device();
    next_try_ = now + kTimeBetweenTries;
    if (!private_turn && switch_.is_on()) {
        switch_.switch_off();
        tell_all();
    }
}

void TalkDesk::tend_device(TimePoint now) {
    using State = voice::SoundKeeper<VoiceDevice>::State;
    const auto state = keeper_.tend(now);
    if (state == State::Lost || state == State::PlayerGone) {
        if (state == State::Lost && switch_.is_on()) {
            static_cast<void>(link_.notices.post(std::string{kNoMicrophone}));
        }
        lose_device(now);
    }
    const auto wanted = need(now);
    if (wanted == used_for_ || now < next_try_) {
        return;
    }
    if (wanted != Need::Nothing) {
        use_device(wanted, now);
        return;
    }
    StartupLog::write("The voices rest, as nobody is near or the world is not private");
    release_device();
}

void TalkDesk::use_device(Need wanted, TimePoint now) {
    if (!using_device_.owns_lock() && !using_device_.try_lock()) {
        return;
    }
    device_.private_turn(link_.private_mic.route != voice::PrivateMicrophone::Route::World);
    const auto trouble = keeper_.start(wanted == Need::Microphone && !script_.is_used());
    const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - now;
    StartupLog::write(
        trouble.empty() ? std::format("{}, ready after {:.0f} ms", device_.in_words(), took.count())
                        : "Voice does not start: " + trouble);
    if (!trouble.empty()) {
        if (link_.private_mic.route == voice::PrivateMicrophone::Route::World && switch_.is_on()) {
            static_cast<void>(link_.notices.post(std::string{kNoMicrophone}));
        }
        lose_device(now);
        return;
    }
    if (std::exchange(used_for_, wanted) == Need::Microphone) {
        chimes_until_ = std::chrono::steady_clock::now() + kChimeLasts;
    }
}
void TalkDesk::chime() {
    const bool is_open = used_for_ == Need::Microphone;
    if (used_for_ != Need::Nothing && is_open != has_chimed_ && keeper_.is_ready()) {
        if (link_.private_mic.route == voice::PrivateMicrophone::Route::World) { device_.chime(is_open); }
        has_chimed_ = is_open;
        chimes_until_ = std::chrono::steady_clock::now() + kChimeLasts;
    }
}

}  // namespace vw::client
