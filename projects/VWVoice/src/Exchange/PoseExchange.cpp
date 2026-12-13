#include <VWVoice/Exchange/PoseExchange.hpp>

#include <algorithm>

namespace vw::voice {
namespace {

constexpr std::chrono::milliseconds kNear{33};
constexpr std::chrono::milliseconds kFar{100};
/// For somebody who holds still, so that nobody takes them for gone.
constexpr std::chrono::milliseconds kStill{500};
/// After this long without a new one the player has taken the headset off.
constexpr std::chrono::milliseconds kOld{300};

constexpr float kNearMetres = 8.0F;
constexpr float kFarMetres = 25.0F;

}  // namespace

std::optional<std::chrono::milliseconds> PoseExchange::time_between(float metres) {
    if (metres > kFarMetres) {
        return std::nullopt;
    }
    return metres <= kNearMetres ? kNear : kFar;
}

std::vector<PoseExchange::Heard> PoseExchange::take() {
    std::vector<Heard> all;
    while (auto heard = heard_.take()) {
        all.push_back(*heard);
    }
    return all;
}

void PoseExchange::look(TimePoint now) {
    if (const auto* shown = shown_.take()) {
        pose_ = shown->pose;
        metres_ = shown->metres;
        shown_at_ = now;
    } else if (now - shown_at_ > kOld) {
        pose_.reset();
    }
}

bool PoseExchange::is_due(PlayerId player, TimePoint now) {
    const auto found = metres_.find(player);
    const auto time = found == metres_.end() ? std::nullopt : time_between(found->second);
    if (!time) {
        sent_.erase(player);
        return false;
    }
    auto& sent = sent_[player];
    const auto is_still = sent.body == pose_->body();
    if (now < sent.next || (is_still && now - sent.last < kStill)) {
        return false;
    }
    // Counted from when it was due, or the steps of the thread would make it rarer.
    sent.next = std::max(sent.next + *time, now);
    sent.last = now;
    sent.body = pose_->body();
    return true;
}

}  // namespace vw::voice
