#include <VWServer/Interest/PoseUpdates.hpp>

#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <functional>

namespace vw::server {
namespace {

static_assert(PoseUpdates::kMaxPerTick <= packets::VWPosesPacket::kMaxPoses);

/// Nobody learns how someone held themselves longer ago than this.
constexpr std::uint32_t kOldTicks = avatar::CoarsePoseWire::kMostAge;

constexpr float squared(float value) {
    return value * value;
}

/// How many ticks may pass between two poses, when there is room for all.
float wanted_ticks(float distance_squared) {
    if (distance_squared <= squared(8.0F)) {
        return 3.0F;
    }
    return distance_squared <= squared(20.0F) ? 5.0F : 10.0F;
}

}  // namespace

void PoseUpdates::hear(const PlayerSession& from, const avatar::TrackedBody& body, std::uint32_t tick) {
    if (from.slot() >= held_.size()) {
        held_.resize(from.slot() + 1);
    }
    // Not written in this tick, so that it is when it is first sent.
    held_[from.slot()] = {.player = from.player(), .heard = tick, .written = tick - 1, .body = body, .pose = {}};
    last_heard_ = tick;
    has_heard_ = true;
}

bool PoseUpdates::has_any(std::uint32_t tick) const {
    return has_heard_ && tick - last_heard_ <= kOldTicks;
}

void PoseUpdates::forget_old(std::uint32_t tick) {
    for (auto& held : held_) {
        if (tick - held.heard > kOldTicks) {
            held = {};
        }
    }
    // Whatever was sent longer ago than that is as good as never sent.
    for (auto& row : last_sent_) {
        while (!row.empty() && tick - row.back() > kOldTicks) {
            row.pop_back();
        }
        if (row.capacity() > 2 * row.size()) {
            row.shrink_to_fit();
        }
    }
}

void PoseUpdates::find_due(const PlayerSession& viewer, std::span<const PlayerSession* const> around,
                           std::uint32_t tick) {
    due_.clear();
    for (const auto* from : around) {
        if (from == &viewer || from->slot() >= held_.size()) {
            continue;
        }
        const auto& held = held_[from->slot()];
        if (held.player != from->player() || tick - held.heard > kOldTicks) {
            continue;
        }
        const auto offset = offset_between(viewer.avatar().position(), from->avatar().position());
        const auto distance_squared = squared(offset.x()) + squared(offset.y()) + squared(offset.z());
        if (distance_squared > squared(kViewMetres)) {
            continue;
        }
        const auto sent = last_sent(viewer, *from);
        const bool is_news = sent == 0 || static_cast<std::int32_t>(held.heard - sent) >= 0;
        const auto urgency = static_cast<float>(tick - sent) / wanted_ticks(distance_squared);
        if (is_news && (sent == 0 || urgency >= 1.0F)) {
            due_.push_back({urgency, from});
        }
    }
}

void PoseUpdates::leave_out_blocked(const PlayerSession& viewer, const land::People& people,
                                    std::uint32_t tick) {
    std::erase_if(due_, [&](const Due& due) {
        const bool is_blocked = people.has_blocked(viewer.person(), due.from->person()) ||
                                people.has_blocked(due.from->person(), viewer.person());
        if (is_blocked) {
            last_sent(viewer, *due.from) = tick;
        }
        return is_blocked;
    });
}

std::vector<wire::CoarsePose> PoseUpdates::write_due(const PlayerSession& viewer, std::uint32_t tick) {
    if (due_.size() > kMaxPerTick) {
        const auto last = due_.begin() + kMaxPerTick;
        std::ranges::nth_element(due_, last, std::ranges::greater{}, &Due::urgency);
        due_.erase(last, due_.end());
    }
    std::vector<wire::CoarsePose> poses;
    poses.reserve(due_.size());
    for (const auto& due : due_) {
        last_sent(viewer, *due.from) = tick;
        auto& held = held_[due.from->slot()];
        // The same for everybody who gets it now.
        if (held.written != tick) {
            held.pose = avatar::CoarsePoseWire::write(held.player, tick - held.heard, held.body);
            held.written = tick;
        }
        poses.push_back(held.pose);
    }
    return poses;
}

std::uint32_t& PoseUpdates::last_sent(const PlayerSession& viewer, const PlayerSession& from) {
    if (viewer.slot() >= last_sent_.size()) {
        last_sent_.resize(viewer.slot() + 1);
    }
    auto& of_viewer = last_sent_[viewer.slot()];
    if (from.slot() >= of_viewer.size()) {
        of_viewer.resize(from.slot() + 1);
    }
    return of_viewer[from.slot()];
}

}  // namespace vw::server
