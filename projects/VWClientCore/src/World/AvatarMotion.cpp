#include <VWClientCore/World/AvatarMotion.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kFullTurn = 2.0F * std::numbers::pi_v<float>;

/// Seconds to cover most of the way to a new direction or speed.
constexpr float kTurnSeconds = 0.10F;
constexpr float kSpeedSeconds = 0.15F;

float shortest_turn(float from, float to) {
    return std::remainder(to - from, kFullTurn);
}

float share_of_way(float seconds, float time_constant) {
    return 1.0F - std::exp(-seconds / time_constant);
}

/// Two steps. People lengthen their steps as they go faster.
float stride_metres(float metres_per_second) {
    return 0.8F + 0.45F * metres_per_second;
}

const wire::AvatarState* find(const AvatarSnapshot& snapshot, std::uint64_t player) {
    const auto found = std::ranges::find(snapshot.avatars, player, &wire::AvatarState::player_id);
    return found == snapshot.avatars.end() ? nullptr : &*found;
}

}  // namespace

void AvatarMotion::add(const AvatarSnapshot& snapshot) {
    if (!history_.empty() && history_.back().visit != snapshot.visit) {
        start_again();
    }
    if (!history_.empty()) {
        const auto ticks =
            static_cast<std::int32_t>(snapshot.server_tick - history_.back().server_tick);
        if (ticks <= 0) {
            return;
        }
        behind_ += static_cast<float>(ticks);
    }
    history_.push_back(snapshot);
}

void AvatarMotion::advance(float seconds) {
    poses_.clear();
    if (history_.empty()) {
        return;
    }
    move_clock(seconds);
    while (history_.size() > 1 && age_of(history_[1]) >= behind_) {
        history_.pop_front();
    }

    const auto& older = history_.front();
    const auto& newer = history_.size() > 1 ? history_[1] : older;
    const auto between = age_of(older) - age_of(newer);
    const auto progress =
        between > 0.0F ? std::clamp((age_of(older) - behind_) / between, 0.0F, 1.0F) : 1.0F;
    for (std::size_t i = 0; i < newer.avatars.size(); ++i) {
        const auto& avatar = newer.avatars[i];
        const auto* before = find(older, avatar.player_id());
        show(before != nullptr ? *before : avatar, avatar, progress,
             i < newer.names.size() ? newer.names[i] : std::string{});
        poses_.back().is_blocked = newer.blocked.contains(PlayerId{avatar.player_id()});
    }
    walk(seconds);
}

void AvatarMotion::start_again() {
    history_.clear();
    last_poses_.clear();
    behind_ = kDelayTicks;
}

/// Runs up to a tenth faster or slower to stay at the wanted delay, which nobody
/// can see.
void AvatarMotion::move_clock(float seconds) {
    const auto correction = std::clamp((behind_ - kDelayTicks) * 0.05F, -0.1F, 0.1F);
    const auto ticks = seconds * static_cast<float>(history_.back().tick_rate_hz);
    behind_ = std::max(behind_ - ticks * (1.0F + correction), 0.0F);
    if (behind_ > kMaxDelayTicks) {
        behind_ = kDelayTicks;
    }
}

void AvatarMotion::show(const wire::AvatarState& older, const wire::AvatarState& newer,
                        float progress, std::string name) {
    const auto& origin = history_.front().origin;
    const auto from = offset_between(origin, older.position());
    const auto to = offset_between(origin, newer.position());
    poses_.push_back({.player = PlayerId{newer.player_id()},
                      .offset = {std::lerp(from.x(), to.x(), progress),
                                 std::lerp(from.y(), to.y(), progress),
                                 std::lerp(from.z(), to.z(), progress)},
                      .yaw = older.yaw() + shortest_turn(older.yaw(), newer.yaw()) * progress,
                      .scale = std::lerp(older.scale(), newer.scale(), progress),
                      .name = std::move(name)});
}

void AvatarMotion::walk(float seconds) {
    for (auto& pose : poses_) {
        const auto found = last_poses_.find(pose.player);
        if (found == last_poses_.end() || seconds <= 0.0F || pose.scale <= 0.0F) {
            continue;
        }
        const auto& last = found->second;
        const auto metres =
            std::hypot(pose.offset.x() - last.offset.x(), pose.offset.z() - last.offset.z()) /
            pose.scale;
        pose.yaw = last.yaw + shortest_turn(last.yaw, pose.yaw) * share_of_way(seconds, kTurnSeconds);
        pose.metres_per_second = std::lerp(last.metres_per_second, metres / seconds,
                                           share_of_way(seconds, kSpeedSeconds));
        pose.stride = std::remainder(
            last.stride + kFullTurn * metres / stride_metres(pose.metres_per_second), kFullTurn);
    }

    std::erase_if(last_poses_, [&](const auto& entry) {
        return std::ranges::find(poses_, entry.first, &AvatarPose::player) == poses_.end();
    });
    for (const auto& pose : poses_) {
        last_poses_.insert_or_assign(pose.player, pose);
    }
}

float AvatarMotion::age_of(const AvatarSnapshot& snapshot) const {
    return static_cast<float>(history_.back().server_tick - snapshot.server_tick);
}

}  // namespace vw::client
