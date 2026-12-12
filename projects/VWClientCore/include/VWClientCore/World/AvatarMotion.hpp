#pragma once

#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>

#include <cstddef>
#include <deque>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Turns the server's few pictures a second into smooth movement. It shows a
/// moment slightly in the past, so there is nearly always a later picture to move
/// towards, and a lost one goes unnoticed.
class AvatarMotion {
public:
    /// How far behind the newest picture it stays: 100 ms at 30 ticks a second.
    static constexpr float kDelayTicks = 3.0F;
    /// Further behind than this it jumps ahead instead of catching up.
    static constexpr float kMaxDelayTicks = 15.0F;

    void add(const AvatarSnapshot& snapshot);

    /// Moves everyone on by the time since the last frame.
    void advance(float seconds);

    [[nodiscard]] std::span<const AvatarPose> poses() const { return poses_; }

private:
    void start_again();
    void move_clock(float seconds);
    void show(const wire::AvatarState& older, const wire::AvatarState& newer, float progress,
              std::string name);
    void walk(float seconds);

    /// Ticks from a picture to the newest one.
    [[nodiscard]] float age_of(const AvatarSnapshot& snapshot) const;

    std::deque<AvatarSnapshot> history_;
    /// How many ticks the moment being shown lies before the newest picture.
    float behind_ = kDelayTicks;
    std::vector<AvatarPose> poses_;
    std::map<PlayerId, AvatarPose> last_poses_;
};

}  // namespace vw::client
