#pragma once

#include <VWClientCore/Movement/EvenGround.hpp>
#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/ViewHeight.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <numbers>
#include <optional>

namespace vw::client {

/// Carries the player through the world over the ground. Speed always changes
/// gradually, and nothing turns unless the player asks, so it stays comfortable.
template <typename Ground>
    requires std::derived_from<Ground, IGround<Ground>>
class Walker {
public:
    static constexpr float kSpeedUpPerSecond = 4.0F;
    static constexpr float kSlowDownPerSecond = 5.0F;
    static constexpr float kTurn = std::numbers::pi_v<float> / 6.0F;

    /// `ground` must outlive the walker.
    explicit Walker(const Ground& ground) : footing_(ground), even_ground_(ground) {}

    /// Moves on by one frame. `in_room` is where the player's own feet took them.
    void step(const WalkInput& input, const PlayerStance& in_room, float seconds) {
        constexpr float kLongestFrame = 0.1F;
        seconds = std::min(seconds, kLongestFrame);
        turn(input.turns_right, in_room);
        if (input.jump.jumps && !takeoff_) {
            takeoff_ = Takeoff{room_.height(), view_.metres()};
        }
        if (!takeoff_ && !input.keeps_way) {
            // They keep going where they look, at the same speed.
            turn_velocity(in_room.yaw - yaw_in_room_);
        }
        yaw_in_room_ = in_room.yaw;
        if (seconds > 0.0F) {
            const auto place = room_.to_world(in_room);
            if (!takeoff_) {
                change_speed(input, place.yaw, seconds);
            }
            walk(place, seconds);
        }
        if (takeoff_) {
            fly(in_room, input.jump.own_metres_up, seconds);
        } else {
            follow_ground(in_room, seconds);
        }
    }

    void set_pace(const Pace& pace) { pace_ = pace; }
    /// 1 is life size. Bigger people take longer steps and jump higher.
    void set_scale(float scale) { scale_ = scale; }

    /// For when the server says that the player is somewhere else.
    void put_at(const PlayerStance& in_room, float x, float z) {
        room_.put(in_room, x, z);
        velocity_ = {};
        is_on_ground_ = false;
        takeoff_.reset();
        metres_up_ = 0.0F;
    }

    /// Where the player's feet are.
    [[nodiscard]] const RoomPlacement& room() const { return room_; }
    /// The height of the room as the player sees it.
    [[nodiscard]] float view_height() const { return view_.metres(); }
    /// How far a jump has the feet above the ground.
    [[nodiscard]] float metres_up() const { return metres_up_; }
    [[nodiscard]] float metres_per_second() const { return std::hypot(velocity_.x, velocity_.z); }
    /// Which way in the world they walk, as in PlayerStance. Empty while they stand.
    [[nodiscard]] std::optional<float> walks_towards() const {
        constexpr float kStands = 0.15F;
        return metres_per_second() > kStands * scale_
                   ? std::optional{std::atan2(-velocity_.x, -velocity_.z)}
                   : std::nullopt;
    }
    [[nodiscard]] bool is_moving() const { return metres_per_second() > 0.0F || metres_up_ > 0.0F; }

private:
    using Vector = typename Footing<Ground>::Step;

    struct Takeoff {
        float height;
        float view;
        float seconds = 0.0F;
    };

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
        if (metres_per_second() <= 0.0F) {
            return;
        }
        const auto step = footing_.allowed(place.x, place.z,
                                           {velocity_.x * seconds, velocity_.z * seconds});
        room_.move_by(step.x, step.z);
        velocity_ = {step.x / seconds, step.z / seconds};
    }

    /// Along the arc until it meets the ground. The player's own hop already lifts
    /// their eyes, so the room rises by that much less.
    void fly(const PlayerStance& in_room, float own_metres_up, float seconds) {
        takeoff_->seconds += seconds;
        const auto place = room_.to_world(in_room);
        const auto ground = footing_.height_at(place.x, place.z).value_or(takeoff_->height);
        const auto feet = takeoff_->height + JumpArc::height_at(takeoff_->seconds, scale_);
        const bool has_landed = feet <= ground && takeoff_->seconds > JumpArc::seconds(scale_) / 2;
        metres_up_ = has_landed ? 0.0F : std::max(feet - ground, 0.0F);
        room_.set_height(ground + metres_up_ - own_metres_up);
        view_.fly(takeoff_->view + feet - takeoff_->height - own_metres_up,
                  JumpArc::speed_at(takeoff_->seconds, scale_));
        if (has_landed) {
            takeoff_.reset();
        }
    }

    /// Nobody falls where no land has arrived.
    void follow_ground(const PlayerStance& in_room, float seconds) {
        const auto place = room_.to_world(in_room);
        const auto height = footing_.height_at(place.x, place.z);
        if (!height) {
            return;
        }
        room_.set_height(*height);
        const auto even = even_ground_.height_at(place.x, place.z).value_or(*height);
        if (!is_on_ground_) {
            view_.put(*height);
        }
        view_.follow(*height, even, scale_, seconds);
        is_on_ground_ = true;
    }

    Footing<Ground> footing_;
    EvenGround<Ground> even_ground_;
    RoomPlacement room_;
    ViewHeight view_;
    Pace pace_;
    Vector velocity_;
    std::optional<Takeoff> takeoff_;
    float metres_up_ = 0.0F;
    float scale_ = 1.0F;
    float yaw_in_room_ = 0.0F;
    bool is_on_ground_ = false;
};

}  // namespace vw::client
