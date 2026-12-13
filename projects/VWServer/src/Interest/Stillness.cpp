#include <VWServer/Interest/Stillness.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>
#include <cstring>
#include <numbers>
#include <utility>

namespace vw::server {
namespace {

/// Further than anybody gets in one tick. They were put elsewhere and did not walk.
constexpr float kJumpMetres = 2.0F;

bool is_turned(float from, float to) {
    return std::abs(std::remainder(to - from, 2.0F * std::numbers::pi_v<float>)) > Stillness::kRadians;
}

/// The same place, in a move of now.
wire::AvatarState standing(const wire::AvatarState& stood, const wire::AvatarState& now) {
    return {now.player_id(), now.sequence(), stood.position(), {}, stood.yaw(), now.scale()};
}

}  // namespace

void Stillness::look_at(const PlayerSession& session, std::uint32_t tick) {
    if (session.slot() >= seen_.size()) {
        seen_.resize(session.slot() + 1);
    }
    auto& seen = seen_[session.slot()];
    const auto& now = session.avatar();
    if (seen.player != session.player()) {
        seen = {session.player(), now, now, now, tick, false, false};
        return;
    }
    const auto started = std::exchange(seen.starts, false);
    if (seen.is_still && !started && std::memcmp(&seen.last, &now, sizeof(now)) == 0) {
        return;
    }
    seen.last = now;
    const auto metres = metres_between(seen.stood.position(), now.position());
    if (metres > kMetres || is_turned(seen.stood.yaw(), now.yaw()) || now.scale() != seen.stood.scale()) {
        seen.starts = seen.is_still;
        seen.told = seen.starts && metres < kJumpMetres ? standing(seen.stood, now) : now;
        seen.stood = now;
        seen.moved_at = tick;
        seen.is_still = false;
        return;
    }
    seen.is_still = tick - seen.moved_at >= kTicksToSettle;
    seen.told = seen.is_still ? standing(seen.stood, now) : now;
}

}  // namespace vw::server
