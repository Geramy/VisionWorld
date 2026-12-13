#pragma once

#include "Walker.hpp"

#include <VWBot/Link/BadTransport.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>

namespace vw::bot {

/// How often a headset draws. Every so many frames one takes three times as long.
struct FrameRate {
    int frames_per_second = 90;
    int slow_frame_every = 0;
};

/// A person in the app, without what it draws: the app's own classes for the visit and for
/// the movement of others, used at the same pace as in the app. It notes what the person
/// would have seen.
class Visitor {
public:
    /// What happened since the last call of seen().
    struct Seen {
        std::uint32_t corrections = 0;
        /// The furthest that another moved in one frame beyond what their speed explains.
        float longest_jump_metres = 0.0F;
        /// The longest time that another, who never stops, stood still.
        float longest_halt_seconds = 0.0F;
        /// The longest time without any news of the other.
        float longest_silence_seconds = 0.0F;
    };

    Visitor(net::LoopbackTransport transport, const LinkQuality& link, std::uint32_t seed,
            FrameRate rate, const TimePoint& now)
        : now_(now),
          started_at_(now),
          transport_(std::move(transport), link, seed, [this] { return now_; }),
          rate_(rate),
          visit_(transport_, PeerId{1000}, visits_, "Visitor") {}

    Visitor(const Visitor&) = delete;
    Visitor& operator=(const Visitor&) = delete;

    /// Call it every millisecond.
    void live() {
        transport_.carry();
        if (now_ >= next_poll_at_) {
            next_poll_at_ = now_ + std::chrono::microseconds{1'000'000 / 60};
            poll();
        }
        if (now_ >= next_frame_at_) {
            draw();
        }
    }

    [[nodiscard]] const auto& visit() const { return visit_; }
    [[nodiscard]] std::optional<CloudWeather> sky() const { return visit_.weather_at(now_); }
    [[nodiscard]] Seen seen() {
        halted_seconds_ = 0.0F;
        return std::exchange(seen_, {});
    }

private:
    /// As WorldConnection does it.
    void poll() {
        if (const auto snapshot = visit_.receive([this] { return now_; })) {
            start_ = snapshot->start;
            motion_.add(*snapshot, client::Scene{*start_});
            listen(snapshot->avatars);
        }
        seen_.corrections += visit_.take_correction() ? 1 : 0;
        if (++polls_ % 2 == 0 && start_) {
            const auto seconds = std::chrono::duration<float>(now_ - started_at_).count();
            const auto walked = Walker::at(seconds);
            visit_.stand({.place = moved_by(*start_, {walked.x, 0, walked.z})}, 1.0F / 30.0F,
                         static_cast<std::uint32_t>(seconds * 1000.0F));
        }
    }

    /// The other is heard of when there is news of them, however many pictures come.
    void listen(const std::vector<wire::AvatarState>& others) {
        if (others.empty() || others.front().sequence() == heard_sequence_) {
            return;
        }
        const auto silence = std::chrono::duration<float>(now_ - heard_at_).count();
        seen_.longest_silence_seconds = std::max(seen_.longest_silence_seconds, silence);
        heard_at_ = now_;
        heard_sequence_ = others.front().sequence();
    }

    void draw() {
        const auto is_slow = rate_.slow_frame_every > 0 && ++frames_ % rate_.slow_frame_every == 0;
        const auto length = std::chrono::microseconds{1'000'000 / rate_.frames_per_second} * (is_slow ? 3 : 1);
        const auto seconds = std::chrono::duration<float>(now_ - drawn_at_).count();
        next_frame_at_ = now_ + length;
        drawn_at_ = now_;
        motion_.advance(seconds);
        if (motion_.poses().empty()) {
            shown_.reset();
            return;
        }
        const auto place = motion_.poses().front().offset;
        if (shown_) {
            const auto metres = std::hypot(place.x() - shown_->x(), place.z() - shown_->z());
            seen_.longest_jump_metres =
                std::max(seen_.longest_jump_metres, metres - Walker::kMetresPerSecond * seconds);
            halted_seconds_ = metres < 0.001F ? halted_seconds_ + seconds : 0.0F;
            seen_.longest_halt_seconds = std::max(seen_.longest_halt_seconds, halted_seconds_);
        }
        shown_ = place;
    }

    const TimePoint& now_;
    TimePoint started_at_;
    BadTransport<net::LoopbackTransport> transport_;
    FrameRate rate_;
    std::uint32_t visits_ = 0;
    client::WorldVisit<BadTransport<net::LoopbackTransport>> visit_;
    client::AvatarMotion motion_;
    /// Where the server let them in.
    std::optional<wire::WorldPosition> start_;
    TimePoint next_poll_at_{};
    TimePoint next_frame_at_{};
    TimePoint drawn_at_{};
    TimePoint heard_at_{};
    std::uint32_t heard_sequence_ = 0;
    int polls_ = 0;
    int frames_ = 0;
    std::optional<wire::Vec3> shown_;
    float halted_seconds_ = 0.0F;
    Seen seen_;
};

}  // namespace vw::bot
