#pragma once

#include <VWClientCore/Movement/WalkGoal.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Walks to what the player looked at. The system tells where the eyes look only when a
/// pinch begins, so after that the head steers: turning it past the goal bends the way, and
/// turning it clearly away leaves the goal for wherever the head faces.
class WalkTo {
public:
    /// How far from the middle of a person they stop, and when they go on.
    static constexpr float kBesideMetres = 1.5F;
    static constexpr float kGoOnMetres = 2.2F;
    /// A look down at one's feet is no step.
    static constexpr float kAtFeetMetres = 1.0F;

    void begin(const WalkGoal& goal, const PlayerStance& in_world, bool runs);

    /// Call it once a frame.
    [[nodiscard]] WalkInput update(const PlayerStance& in_world, std::span<const AvatarPose> people,
                                   float seconds);

    /// Stops when something blocks the way.
    void notice_speed(float metres_per_second, float seconds);
    void forget() { goal_.reset(); }

    [[nodiscard]] bool is_on() const { return goal_.has_value(); }
    [[nodiscard]] bool runs() const { return is_on() && runs_; }
    /// Where they are going, to mark it. Empty when it is only a direction.
    [[nodiscard]] std::optional<WalkGoal::Place> destination() const;

private:
    enum class State : std::uint8_t {
        /// To the goal.
        Going,
        /// Until the head turns clearly elsewhere.
        Standing,
        /// Where the head faces.
        Steering,
    };

    void look_for_goal(const PlayerStance& in_world, std::span<const AvatarPose> people);
    void stand();
    /// The way they walk.
    [[nodiscard]] float steered(float seconds);
    /// The share of full walking, and of running beyond it.
    [[nodiscard]] float pace();
    [[nodiscard]] float run() const;

    std::optional<WalkGoal> goal_;
    State state_ = State::Going;
    bool runs_ = false;
    bool is_beside_ = false;
    bool is_walking_ = false;
    float head_yaw_ = 0.0F;
    float metres_left_ = 0.0F;
    float blocked_seconds_ = 0.0F;
    /// The head may face this far from the way. It follows the eyes there, so this shrinks.
    float free_turn_ = 0.0F;
};

}  // namespace vw::client
