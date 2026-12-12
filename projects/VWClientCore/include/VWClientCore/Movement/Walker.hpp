#pragma once

#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <numbers>

namespace vw::client {

/// Carries the player through the world over the ground. Speed always changes
/// gradually, and nothing turns unless the player asks, so it stays comfortable.
template <typename Ground>
    requires std::derived_from<Ground, IGround<Ground>>
class Walker {
public:
    static constexpr float kSpeedUpPerSecond = 2.5F;
    static constexpr float kSlowDownPerSecond = 5.0F;
    static constexpr float kTurn = std::numbers::pi_v<float> / 6.0F;

    /// `ground` must outlive the walker.
    explicit Walker(const Ground& ground) : ground_(ground), footing_(ground) {}

    /// Moves on by one frame. `in_room` is where the player's own feet took them.
    void step(const WalkInput& input, const PlayerStance& in_room, float seconds) {
        constexpr float kLongestFrame = 0.1F;
        seconds = std::min(seconds, kLongestFrame);
        turn(input.turns_right, in_room);
        // They keep going where they look, at the same speed.
        turn_velocity(in_room.yaw - yaw_in_room_);
        yaw_in_room_ = in_room.yaw;
        if (seconds > 0.0F) {
            const auto place = room_.to_world(in_room);
            change_speed(input, place.yaw, seconds);
            walk(place, seconds);
        }
        follow_ground(in_room, seconds);
    }

    void set_pace(const Pace& pace) { pace_ = pace; }
    /// 1 is life size. Bigger people take longer steps.
    void set_scale(float scale) { scale_ = scale; }

    /// For when the server says that the player is somewhere else.
    void put_at(const PlayerStance& in_room, float x, float z) {
        room_.put(in_room, x, z);
        velocity_ = {};
        is_on_ground_ = false;
    }

    [[nodiscard]] const RoomPlacement& room() const { return room_; }
    [[nodiscard]] float metres_per_second() const { return std::hypot(velocity_.x, velocity_.z); }

private:
    using Vector = typename Footing<Ground>::Step;

    void turn(int turns_right, const PlayerStance& in_room) {
        if (turns_right == 0) {
            return;
        }
        const auto angle = -static_cast<float>(turns_right) * kTurn;
        room_.turn_about(in_room, angle);
        turn_velocity(angle);
    }

    void turn_velocity(float angle) {
        const auto c = std::cos(angle);
        const auto s = std::sin(angle);
        velocity_ = {velocity_.x * c + velocity_.z * s, velocity_.z * c - velocity_.x * s};
    }

    void change_speed(const WalkInput& input, float yaw, float seconds) {
        const auto speed = std::lerp(pace_.walk, pace_.run, input.run) * scale_;
        const auto c = std::cos(yaw);
        const auto s = std::sin(yaw);
        const Vector wanted{(input.right * c - input.forward * s) * speed,
                            (-input.right * s - input.forward * c) * speed};
        const Vector change{wanted.x - velocity_.x, wanted.z - velocity_.z};
        const auto size = std::hypot(change.x, change.z);
        constexpr float kSmoothSeconds = 0.08F;
        constexpr float kNothing = 0.05F;
        const auto wanted_speed = std::hypot(wanted.x, wanted.z);
        const bool has_stopped = wanted_speed == 0.0F && size < kNothing;
        const auto smooth =
            has_stopped ? size : size * (1.0F - std::exp(-seconds / kSmoothSeconds));
        const auto limit = seconds * scale_ *
                           (wanted_speed < metres_per_second() ? kSlowDownPerSecond
                                                               : kSpeedUpPerSecond);
        const auto share = size > 0.0F ? std::min(smooth, limit) / size : 1.0F;
        velocity_ = {velocity_.x + change.x * share, velocity_.z + change.z * share};
    }

    void walk(const PlayerStance& place, float seconds) {
        const auto speed = metres_per_second();
        if (speed <= 0.0F) {
            return;
        }
        // The same speed along the slope covers less of the map.
        const auto ground = ground_.at(place.x, place.z);
        const auto slope =
            (ground.rise_x * velocity_.x + ground.rise_z * velocity_.z) / speed;
        const auto scale = seconds / std::hypot(1.0F, slope);
        const auto step = footing_.allowed(place.x, place.z,
                                           {velocity_.x * scale, velocity_.z * scale});
        room_.move_by(step.x, step.z);
        velocity_ = {step.x / scale, step.z / scale};
    }

    /// Bumps in the ground are felt gently.
    void follow_ground(const PlayerStance& in_room, float seconds) {
        constexpr float kSmoothSeconds = 0.15F;
        const auto place = room_.to_world(in_room);
        const auto height = footing_.height_at(place.x, place.z);
        const auto share = is_on_ground_ ? 1.0F - std::exp(-seconds / kSmoothSeconds) : 1.0F;
        room_.set_height(std::lerp(room_.height(), height, share));
        is_on_ground_ = true;
    }

    const Ground& ground_;
    Footing<Ground> footing_;
    RoomPlacement room_;
    Pace pace_;
    float scale_ = 1.0F;
    Vector velocity_;
    float yaw_in_room_ = 0.0F;
    bool is_on_ground_ = false;
};

}  // namespace vw::client
