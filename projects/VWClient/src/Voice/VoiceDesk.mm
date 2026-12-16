#include <VWClient/Voice/VoiceDesk.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Voice/MicrophonePermission.hpp>
#include <VWVoice/Codec/Loudness.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <numbers>
#include <string>
#include <utility>

namespace vw::client {

void TalkDesk::add_companion_options(OptionList& options, VoiceLink& link) {
    const auto owned = [&link](const Target& target) {
        return target.companion == CompanionRole::Own && target.player == link.own_bot.load();
    };
    options.add(Ability::Companion, {
        .id = "lemon-conversation", .name = "Start Conversation",
        .name_for = [&link](const Target&) {
            return link.lemon_active ? "End Conversation" : "Start Conversation";
        },
        .symbol = "waveform", .place = OptionPlace::First, .applies = owned,
        .act = [&link](const Target& target) { link.requested_bot = target.player; }});
    options.add(Ability::Companion, {
        .id = "lemon-fresh", .name = "Start Fresh", .symbol = "arrow.counterclockwise",
        .applies = owned, .act = [&link](const Target& target) { link.fresh_bot = target.player; }});
#ifdef VW_DEVELOPMENT
    options.add(Ability::Companion, {
        .id = "lemon-dismiss-test-message", .name = "Dismiss Test Instructions", .symbol = "xmark",
        .applies = [&link, owned](const Target& target) { return owned(target) && link.lemon_message_shown; },
        .act = [&link](const Target&) { link.lemon_message_dismiss = true; }});
#endif
}

VoiceDesk::VoiceDesk(VoiceLink& link, std::shared_ptr<NeighbourLink> neighbours,
                     OptionList& options)
    : link_(link),
      talks_(link, std::move(neighbours), options),
      device_({.play =
                   [this](std::size_t seat, std::span<float> out) {
                       exchange_.play(seat, out, std::chrono::steady_clock::now());
                   },
               .hear = [this](std::span<const float> sound) {
                   exchange_.microphone().write(sound);
               }}),
      keeper_(device_, StartupLog::write) {
    link_.is_trying = false;
}

void VoiceDesk::update(const Scene& scene, std::vector<Remark> remarks) {
    remarks_ = std::move(remarks);
    talks_.update(scene.people, scene.head, scene.room);
    if (scene.player && link_.wants_trial.exchange(false) && !partner_) {
        begin_trial(scene);
    }
    if (is_over_.exchange(false)) {
        partner_.reset();
        exchange_.set_neighbours({});
    }
    people_.assign(scene.people.begin(), scene.people.end());
    if (const auto* face = link_.lemon_face.take()) { lemon_face_ = *face; }
    for (auto& person : people_) {
        if (person.companion == CompanionRole::Own && person.player == lemon_face_.bot) {
            const auto level = static_cast<unsigned int>(std::clamp(lemon_face_.level, 0.0F, 1.0F) * 255.0F);
            person.lemon_expression = lemon_face_.expression | (level << 8);
        }
        person.voice_level = voice::shown_level(talks_.loudness_of(person.player));
    }
    if (partner_) {
        partner_->voice_level =
            voice::shown_level(exchange_.conversation().loudness_of(partner_->player));
        people_.push_back(*partner_);
    }
    places_.publish(
        voice::HeardPlaces::of(exchange_.conversation(), people_, scene.head, scene.room));
    while (auto words = captions_.take()) {
        remarks_.push_back({.speaker = voice::TrialPartner::kPartner,
                           .text = std::move(*words),
                           .heard_at = std::chrono::steady_clock::now()});
    }
}

void VoiceDesk::begin_trial(const Scene& scene) {
    // Two metres ahead and a little to the left, looking at the player.
    const auto me = scene.room.to_world(*scene.player);
    const auto towards = me.yaw + 0.3F;
    const auto x = me.x - 2.0F * std::sin(towards);
    const auto z = me.z - 2.0F * std::cos(towards);
    link_.is_trying = true;
    partner_ = {.player = voice::TrialPartner::kPartner,
                .offset = {x, scene.ground.at(x, z).height, z},
                .yaw = towards + std::numbers::pi_v<float>,
                .name = "Echo"};
    exchange_.set_neighbours(
        {{.player = voice::TrialPartner::kPartner, .endpoint = {}, .local_endpoints = {}}});
    thread_ = std::jthread{[this](const std::stop_token& stop) { run(stop); }};
}

TrialSpeech::Sentences VoiceDesk::sentences(const std::stop_token& stop) {
    constexpr std::chrono::seconds kLongestWait{10};
    const auto speech = std::make_shared<Mailbox<TrialSpeech::Sentences, 1>>();
    TrialSpeech::make([speech](TrialSpeech::Sentences all) {
        static_cast<void>(speech->post(std::move(all)));
    });
    const auto ends_at = std::chrono::steady_clock::now() + kLongestWait;
    while (!stop.stop_requested() && std::chrono::steady_clock::now() < ends_at) {
        if (auto all = speech->take()) {
            return *std::move(all);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    StartupLog::write("The system reads nothing out, so tones take the place of the sentences");
    return TrialSpeech::tones();
}

void VoiceDesk::run(const std::stop_token& stop) {
    StartupLog::write("The trial of voices begins");
    const auto words = sentences(stop);
    const auto answer = std::make_shared<std::promise<bool>>();
    auto is_allowed = answer->get_future();
    MicrophonePermission::ask([answer](bool yes) { answer->set_value(yes); });
    while (is_allowed.wait_for(std::chrono::milliseconds{50}) != std::future_status::ready) {
        if (stop.stop_requested()) {
            return;
        }
    }
    const auto has_microphone = is_allowed.get();
    const std::scoped_lock using_device{link_.device};
    const auto trouble = keeper_.start(has_microphone);
    StartupLog::write(trouble.empty() ? device_.in_words() : "Voice does not start: " + trouble);
    if (!has_microphone) {
        static_cast<void>(captions_.post("The microphone is not allowed."));
    }

    exchange_.switch_microphone(has_microphone);
    voice::VoiceTrial trial{street_, words};
    while (keeper_.is_wanted() && !trial.is_over() && !stop.stop_requested()) {
        const auto now = std::chrono::steady_clock::now();
        keeper_.tend(now);
        exchange_.step(now);
        step_trial(trial, now);
        if (const auto* places = places_.take()) {
            device_.place(*places);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }
    exchange_.switch_microphone(false);
    keeper_.stop();
    for (const auto& line : trial.in_words()) {
        StartupLog::write(line);
    }
    link_.is_trying = false;
    is_over_ = true;
}

void VoiceDesk::step_trial(voice::VoiceTrial& trial, TimePoint now) {
    if (trial.step(now, exchange_.microphone_loudness(), exchange_.packets_spoken()) &&
        !trial.is_over()) {
        const auto& part = trial.part();
        device_.set_bare(!part.cancels_echo);
        if (!part.words.empty()) {
            static_cast<void>(captions_.post(std::string{part.words}));
        }
    }
}

}  // namespace vw::client
