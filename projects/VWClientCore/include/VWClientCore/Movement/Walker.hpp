#pragma once

#include <VWClientCore/Movement/EvenGround.hpp>
#include <VWClientCore/Movement/Footing.hpp>
#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/Movement/IObstacles.hpp>
#include <VWClientCore/Movement/Momentum.hpp>
#include <VWClientCore/Movement/Pace.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/Swim.hpp>
#include <VWClientCore/Movement/ViewHeight.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <numbers>
#include <optional>

namespace vw::client {

/// Carries the player through the world over the ground. Speed always changes
/// gradually, and nothing turns unless the player asks, so it stays comfortable.
template <typename Ground, typename Obstacles = OpenAir>
    requires std::derived_from<Ground, IGround<Ground>> &&
             std::derived_from<Obstacles, IObstacles<Obstacles>>
class Walker {
public:
    static constexpr float kTurn = std::numbers::pi_v<float> / 6.0F;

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
        turn(input.turns_right, in_room);
        if (input.jump.jumps && !takeoff_ && !swim_.is_swimming()) {
            takeoff_ = Takeoff{room_.height(), view_.metres()};
        }
        if (!takeoff_ && !input.keeps_way) {
            // They keep going where they look, at the same speed.
            momentum_.turn(in_room.yaw - yaw_in_room_);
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
            swim_.advance(input, pace_.walk * scale_, deepest_at(room_.to_world(in_room)), scale_,
                          seconds);
            follow_ground(in_room, seconds);
        }
    }

    void set_pace(const Pace& pace) { pace_ = pace; }
    /// 1 is life size. Bigger people take longer steps and jump higher.
    void set_scale(float scale) { scale_ = scale; }

    /// For when the server says that the player is somewhere else.
    void put_at(const PlayerStance& in_room, float x, float z) {
        room_.put(in_room, x, z);
        momentum_ = {};
        swim_ = {};
        is_on_ground_ = false;
        takeoff_.reset();
        metres_up_ = 0.0F;
        metres_on_thing_ = 0.0F;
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
    /// How far the feet are above the land, in a jump or on top of a thing. Less than
    /// nothing for a diver, as swimmers at the surface count as on land.
    [[nodiscard]] float metres_above_land() const {
        return metres_on_thing_ + metres_up_ - swim_.metres_under();
    }
    [[nodiscard]] float metres_per_second() const { return momentum_.metres_per_second(); }
    /// Which way in the world they walk, as in PlayerStance. Empty while they stand.
    [[nodiscard]] std::optional<float> walks_towards() const {
        constexpr float kStands = 0.15F;
        return momentum_.way(kStands * scale_);
    }
    /// Where the water is too deep to stand.
    [[nodiscard]] bool is_swimming() const { return swim_.is_swimming(); }
    [[nodiscard]] bool is_moving() const { return metres_per_second() > 0.0F || metres_up_ > 0.0F; }

private:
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
        momentum_.turn(angle);
    }

    void change_speed(const WalkInput& input, float yaw, float seconds) {
        const auto speed = std::lerp(pace_.walk, pace_.run, input.run) * scale_;
        momentum_.change({.right = input.right,
                          .forward = input.forward,
                          .metres_per_second = speed * swim_.share_of_pace(input),
                          .yaw = yaw},
                         scale_, seconds);
    }

    void walk(const PlayerStance& place, float seconds) {
        if (metres_per_second() <= 0.0F) {
            return;
        }
        const auto wanted = momentum_.in(seconds);
        // Whoever stands on a bridge need not care how steep or deep it is below.
        const auto on_land =
            is_on_thing_ ? wanted : footing_.allowed(place.x, place.z, wanted);
        const auto step = obstacles_.allowed(feet_at(place), on_land, scale_);
        room_.move_by(step.x, step.z);
        momentum_.went(step, seconds);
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
        const auto rise =
            takeoff_->height + JumpArc::height_at(takeoff_->seconds, scale_) - feet;
        if (rise <= 0.0F) {
            return;
        }
        const auto too_far =
            rise - obstacles_.room_above({place.x, feet, place.z}, rise, scale_);
        takeoff_->height -= too_far;
        takeoff_->view -= too_far;
    }

    [[nodiscard]] wire::Vec3 feet_at(const PlayerStance& place) const {
        return {place.x, room_.height(), place.z};
    }

    /// How far a swimmer could dive. Empty for whoever can stand.
    [[nodiscard]] std::optional<float> deepest_at(const PlayerStance& place) const {
        const auto bottom = footing_.bottom_at(place.x, place.z);
        if (!bottom || is_on_thing_) {
            return std::nullopt;
        }
        const auto thing = obstacles_.floor_at(feet_at(place), *bottom, scale_);
        return *footing_.height_at(place.x, place.z) - std::max(*bottom, thing.value_or(*bottom));
    }

    /// The land, or whatever stands on it and is higher. Empty where the land is unknown.
    [[nodiscard]] std::optional<float> floor_at(const PlayerStance& place) {
        const auto land = footing_.height_at(place.x, place.z);
        is_on_thing_ = false;
        if (!land) {
            return land;
        }
        const auto thing = obstacles_.floor_at(feet_at(place), *land, scale_);
        is_on_thing_ = thing && *thing > *land;
        metres_on_thing_ = is_on_thing_ ? *thing - *land : 0.0F;
        return is_on_thing_ ? *thing : *land - swim_.metres_under();
    }

    /// Nobody falls where no land has arrived.
    void follow_ground(const PlayerStance& in_room, float seconds) {
        const auto place = room_.to_world(in_room);
        const auto height = floor_at(place);
        if (!height) {
            return;
        }
        room_.set_height(*height);
        const bool is_even = is_on_thing_ || swim_.metres_under() > 0.0F;
        const auto even =
            is_even ? *height : even_ground_.height_at(place.x, place.z).value_or(*height);
        if (!is_on_ground_) {
            view_.put(*height);
        }
        view_.follow(*height, even, scale_, seconds);
        is_on_ground_ = true;
    }

    Footing<Ground> footing_;
    EvenGround<Ground> even_ground_;
    const Obstacles& obstacles_ = OpenAir::everywhere();
    RoomPlacement room_;
    ViewHeight view_;
    Swim swim_;
    Pace pace_;
    Momentum momentum_;
    std::optional<Takeoff> takeoff_;
    float metres_up_ = 0.0F;
    float metres_on_thing_ = 0.0F;
    float scale_ = 1.0F;
    float yaw_in_room_ = 0.0F;
    bool is_on_ground_ = false;
    bool is_on_thing_ = false;
};

}  // namespace vw::client
