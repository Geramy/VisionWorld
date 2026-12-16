#pragma once

#include <VWClientCore/Movement/EvenGround.hpp>
#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/Movement/IObstacles.hpp>
#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/ViewHeight.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <optional>

namespace vw::client {

/// Carries the player over the ground. Speed always changes
/// gradually, and nothing turns unless the player asks, so it stays comfortable.
template <typename Ground, typename Obstacles = OpenAir>
    requires std::derived_from<Ground, IGround<Ground>> &&
             std::derived_from<Obstacles, IObstacles<Obstacles>>
class Walker {
public:
    static constexpr float kSpeedUpPerSecond = 4.0F;
    static constexpr float kSlowDownPerSecond = 5.0F;

    /// `ground` and `obstacles` must outlive the walker.
    explicit Walker(const Ground& ground)
        requires std::same_as<Obstacles, OpenAir>
        : footing_(ground), even_ground_(ground) {}
    Walker(const Ground& ground, const Obstacles& obstacles)
        : footing_(ground), even_ground_(ground), obstacles_(obstacles) {}

    /// Moves on by one frame. `in_room` is where the player's own feet took them.
    void step(const WalkInput& input, const PlayerStance& in_room, float seconds) {
        constexpr float kLongestFrame = 0.1F;
        seconds = std::min(seconds, kLongestFrame);
        turn(input.yaw_speed_right * seconds, in_room);
        if (input.jump.jumps && (!takeoff_ || (input.jump.controller_press && takeoff_->first_seconds == 0.0F))) {
            const auto own_rise = takeoff_ ? input.jump.own_metres_up : 0.0F;
            const auto first = takeoff_ ? std::max(takeoff_->seconds, 0.001F) : 0.0F;
            takeoff_ = {room_.height() + own_rise, view_.metres() + own_rise, 0.0F, first};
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
        metres_on_thing_ = 0.0F;
    }
    /// Seats the player smoothly in a script-defined chair (tracks moving/flying vehicles).
    void sit_at(const PlayerStance& in_room, float x, float y, float z, float land_height,
                std::optional<float> snap_yaw = std::nullopt) {
        constexpr float kSeatedDropMetres = 0.45F;
        if (snap_yaw) { room_.turn_about(in_room, *snap_yaw - room_.to_world(in_room).yaw); }
        room_.put(in_room, x, z);
        const float floor_y = y - kSeatedDropMetres;
        room_.set_height(floor_y);
        view_.put(floor_y);
        velocity_ = {};
        takeoff_.reset();
        metres_up_ = 0.0F;
        metres_on_thing_ = std::max(0.0F, y - land_height);
        is_on_ground_ = true;
        is_on_thing_ = true;
    }
    /// The world is measured from somewhere else now. They walk on as they did.
    void carry(const SceneMove& move) {
        const auto room = move(wire::Vec3{room_.x(), 0.0F, room_.z()});
        room_.move_by(room.x() - room_.x(), room.z() - room_.z());
    }

    /// Where the player's feet are.
    [[nodiscard]] const RoomPlacement& room() const { return room_; }
    /// The height of the room as the player sees it.
    [[nodiscard]] float view_height() const { return view_.metres(); }
    /// How far a jump has the feet above the ground.
    [[nodiscard]] float metres_up() const { return metres_up_; }
    [[nodiscard]] std::optional<JumpArc::Extra> second_jump() const {
        if (!takeoff_ || takeoff_->first_seconds == 0.0F) { return std::nullopt; }
        return JumpArc::Extra{takeoff_->first_seconds, takeoff_->seconds};
    }
    /// How far the feet are above the land, in a jump or on top of a thing.
    [[nodiscard]] float metres_above_land() const { return metres_on_thing_ + metres_up_; }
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
        float first_seconds = 0.0F;
    };
    void turn(float radians_right, const PlayerStance& in_room) {
        if (radians_right == 0.0F) { return; }
        room_.turn_about(in_room, -radians_right);
        turn_velocity(-radians_right);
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
        // At 30 and 60 FPS, the last part of braking takes a whole frame. Use 4.25
        // to stop in about a quarter of the time despite whole-frame sampling.
        constexpr float kScreenControllerBrake = 4.25F;
        const auto response = input.uses_screen_controller && wanted_speed == 0.0F
                                  ? seconds * kScreenControllerBrake
                                  : seconds;
        const auto smooth =
            has_stopped ? size : size * (1.0F - std::exp(-response / kSmoothSeconds));
        const auto limit = response * scale_ *
                           (wanted_speed < metres_per_second() ? kSlowDownPerSecond
                                                               : kSpeedUpPerSecond);
        const auto share = size > 0.0F ? std::min(smooth, limit) / size : 1.0F;
        velocity_ = {velocity_.x + change.x * share, velocity_.z + change.z * share};
    }

    void walk(const PlayerStance& place, float seconds) {
        if (metres_per_second() <= 0.0F) {
            return;
        }
        const Vector wanted{velocity_.x * seconds, velocity_.z * seconds};
        // Whoever stands on a bridge need not care how steep or deep it is below.
        const auto on_land =
            is_on_thing_ ? wanted : footing_.allowed(place.x, place.z, wanted);
        const auto step = obstacles_.allowed(feet_at(place), on_land, scale_);
        room_.move_by(step.x, step.z);
        velocity_ = {step.x / seconds, step.z / seconds};
    }

    /// Along the arc until it meets the ground. The player's own hop already lifts
    /// their eyes, so the room rises by that much less.
    void fly(const PlayerStance& in_room, float own_metres_up, float seconds) {
        takeoff_->seconds += seconds;
        const auto place = room_.to_world(in_room);
        keep_below_ceiling(place, own_metres_up);
        const auto ground = floor_at(place).value_or(takeoff_->height);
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
    /// A jump under a ceiling goes no higher than the head can.
    void keep_below_ceiling(const PlayerStance& place, float own_metres_up) {
        const auto feet = room_.height() + own_metres_up;
        const auto rise = takeoff_->height + JumpArc::height_at(takeoff_->seconds, scale_) - feet;
        if (rise <= 0.0F) { return; }
        const auto too_far = rise - obstacles_.room_above({place.x, feet, place.z}, rise, scale_);
        takeoff_->height -= too_far;
        takeoff_->view -= too_far;
    }
    [[nodiscard]] wire::Vec3 feet_at(const PlayerStance& place) const { return {place.x, room_.height(), place.z}; }
    /// The land, or whatever stands on it and is higher. Empty where the land is unknown.
    [[nodiscard]] std::optional<float> floor_at(const PlayerStance& place) {
        const auto land = footing_.height_at(place.x, place.z);
        is_on_thing_ = false;
        if (!land) { return land; }
        const auto thing = obstacles_.floor_at(feet_at(place), *land, scale_);
        is_on_thing_ = thing && *thing > *land;
        metres_on_thing_ = is_on_thing_ ? *thing - *land : 0.0F;
        return is_on_thing_ ? thing : land;
    }
    /// Nobody falls where no land has arrived.
    void follow_ground(const PlayerStance& in_room, float seconds) {
        const auto place = room_.to_world(in_room);
        const auto height = floor_at(place);
        if (!height) { return; }
        room_.set_height(*height);
        const auto even = is_on_thing_ ? *height : even_ground_.height_at(place.x, place.z, *height);
        if (!is_on_ground_) { view_.put(*height); }
        view_.follow(*height, even, scale_, seconds);
        is_on_ground_ = true;
    }

    Footing<Ground> footing_;
    EvenGround<Ground> even_ground_;
    const Obstacles& obstacles_ = OpenAir::everywhere();
    RoomPlacement room_;
    ViewHeight view_;
    Pace pace_;
    Vector velocity_;
    std::optional<Takeoff> takeoff_;
    float metres_up_ = 0.0F;
    float metres_on_thing_ = 0.0F;
    float scale_ = 1.0F;
    float yaw_in_room_ = 0.0F;
    bool is_on_ground_ = false;
    bool is_on_thing_ = false;
};

}  // namespace vw::client
