#pragma once

#include <VWShared/Core/TickClock.hpp>
#include <VWVoice/Microphone/SoundNews.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <format>
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace vw::voice {

/// Keeps a sound device running from start() to stop(). The system stops one whenever its
/// format changes, also right after the start, and during a call. `Device` has:
///   std::string start(bool with_microphone);  // anew; returns what went wrong, or nothing
///   std::string resume();                     // as it was before the system stopped it
///   void stop();
///   bool is_running() const;
///   std::uint64_t samples_heard() const;      // by the microphone, since the last start
///   std::optional<SoundNews> take_news();
template <typename Device>
class SoundKeeper {
public:
    enum class State : std::uint8_t {
        Off,
        Running,
        /// It comes back by itself.
        Waiting,
        /// Given up. The device is off, as in the next one.
        Lost,
        PlayerGone
    };
    using Log = std::function<void(const std::string&)>;

    SoundKeeper(Device& device, Log log) : device_(device), log_(std::move(log)) {}

    /// Returns what went wrong, or nothing.
    std::string start(bool with_microphone) {
        // What came before is about another start.
        while (device_.take_news()) {
        }
        with_microphone_ = with_microphone;
        needs_anew_ = false;
        tries_ = 0;
        auto trouble = device_.start(with_microphone);
        if (trouble.empty()) {
            run();
        } else {
            stop();
        }
        return trouble;
    }

    void stop() {
        device_.stop();
        state_ = State::Off;
    }

    /// Call it often.
    State tend(TimePoint now) {
        while (const auto news = device_.take_news()) {
            hear(*news, now);
        }
        if (state_ == State::Running) {
            watch(now);
        }
        if (state_ == State::Waiting && now >= next_try_) {
            start_again(now);
        }
        return state_;
    }

    [[nodiscard]] State state() const { return state_; }
    /// From start() on, until stop() or until it cannot be brought back.
    [[nodiscard]] bool is_wanted() const {
        return state_ == State::Running || state_ == State::Waiting;
    }
    /// Whether it plays, and the microphone hears if there is to be one.
    [[nodiscard]] bool is_ready() const {
        return state_ == State::Running && (has_heard_ || !with_microphone_);
    }

private:
    /// Running for so long, it has got over its start.
    static constexpr std::chrono::seconds kSettled{2};
    /// A microphone that hears nothing for so long, not even silence, does not work.
    static constexpr std::chrono::seconds kLongestDeafness{2};
    static constexpr std::chrono::milliseconds kShortestPause{10};
    static constexpr std::chrono::milliseconds kLongestPause{500};
    /// The system does not always say that an interruption is over.
    static constexpr std::chrono::seconds kLongestInterruption{10};
    /// So many times as it was, and then anew.
    static constexpr int kResumes = 4;
    static constexpr int kTries = 10;

    void run() {
        state_ = State::Running;
        // A start may take a second, so the time counts from the next look.
        running_since_.reset();
        has_heard_ = false;
        is_interrupted_ = false;
    }

    void hear(const SoundNews& news, TimePoint now) {
        using Kind = SoundNews::Kind;
        if (!news.words.empty()) {
            log_(news.words);
        }
        if (!is_wanted()) {
            return;
        }
        if (news.kind == Kind::Interrupted) {
            state_ = State::Waiting;
            is_interrupted_ = true;
            tries_ = 0;
            next_try_ = now + kLongestInterruption;
        } else if (news.kind == Kind::InterruptionOver && is_interrupted_) {
            is_interrupted_ = false;
            next_try_ = now;
        } else if (news.kind == Kind::Reset) {
            state_ = State::Waiting;
            needs_anew_ = true;
            next_try_ = now;
        } else if (news.kind == Kind::PlayerGone) {
            end(State::PlayerGone);
        }
    }

    void watch(TimePoint now) {
        const std::chrono::duration<double, std::milli> lasted = now - running_since_.value_or(now);
        running_since_ = running_since_.value_or(now);
        if (!device_.is_running()) {
            log_(std::format("The sound stopped by itself after {:.0f} ms", lasted.count()));
            wait(now);
            return;
        }
        if (with_microphone_ && !has_heard_) {
            has_heard_ = device_.samples_heard() > 0;
            if (has_heard_) {
                log_(std::format("The microphone hears, {:.0f} ms after it opened",
                                 lasted.count()));
            } else if (lasted >= kLongestDeafness) {
                log_("The microphone is open and hears nothing");
                needs_anew_ = true;
                wait(now);
                return;
            }
        }
        if (lasted >= kSettled) {
            tries_ = 0;
        }
    }

    void wait(TimePoint now) {
        state_ = State::Waiting;
        next_try_ = tries_ == 0 ? now
                                : now + std::min(kShortestPause * (1 << (tries_ - 1)),
                                                 kLongestPause);
    }

    void start_again(TimePoint now) {
        if (tries_ == kTries) {
            log_("The sound does not stay on, so it stays off");
            end(State::Lost);
            return;
        }
        const bool is_anew = needs_anew_ || tries_ >= kResumes;
        const auto trouble = is_anew ? device_.start(with_microphone_) : device_.resume();
        if (trouble.empty()) {
            ++tries_;
            needs_anew_ = false;
            log_(std::format("The sound is on again, {}", is_anew ? "made anew" : "as it was"));
            run();
            return;
        }
        log_("The sound does not come back yet: " + trouble);
        needs_anew_ = true;
        if (is_interrupted_) {
            next_try_ = now + kLongestInterruption;
        } else {
            ++tries_;
            wait(now);
        }
    }

    void end(State state) {
        device_.stop();
        state_ = state;
    }

    Device& device_;
    Log log_;
    State state_ = State::Off;
    bool with_microphone_ = false;
    bool has_heard_ = false;
    bool is_interrupted_ = false;
    bool needs_anew_ = false;
    int tries_ = 0;
    std::optional<TimePoint> running_since_;
    TimePoint next_try_{};
};

}  // namespace vw::voice
