#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkTo.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Walks while a pinch is held, and stops softly after it. The hand may move as it likes.
/// Who pinches again at once walks on without a stop, and a short pinch before a held one
/// runs.
class HeldWalk {
public:
    /// Shorter pinches are an accident, or a click of a pinch that can do both.
    static constexpr float kStartSeconds = 0.06F;
    static constexpr float kEitherStartSeconds = 0.3F;
    /// After letting go they walk on for a moment, and then slow down.
    static constexpr float kCoastSeconds = 0.15F;
    static constexpr float kStopSeconds = 0.6F;
    /// A pinch this short, and the next one so soon after it, mean to run.
    static constexpr float kTapSeconds = 0.25F;
    static constexpr float kAgainSeconds = 0.35F;

    /// Call it once a frame. `aim` finds the goal of a new pinch, if it is meant to walk.
    template <typename Aim>
    [[nodiscard]] WalkInput update(const std::optional<Pinch>& hand, const PlayerStance& in_world,
                                   std::span<const AvatarPose> people, float seconds,
                                   const Aim& aim) {
        const auto number = hand ? hand->number : 0;
        if (pinch_ != 0 && number != pinch_) {
            let_go();
        }
        if (number != 0 && number != pinch_) {
            press(*hand, aim(*hand), in_world);
        }
        return walk(in_world, people, seconds);
    }

    void set_may_run(bool may_run) { may_run_ = may_run; }
    void notice_speed(float metres_per_second, float seconds) {
        walk_.notice_speed(metres_per_second, seconds);
    }
    /// The goals stay where they are in the world.
    void carry(const SceneMove& move) {
        walk_.carry(move);
        if (waiting_) {
            waiting_->carry(move);
        }
    }
    /// The pinch that is held does not walk any more.
    void give_way();

    /// Whether they walk with this pinch or are about to stop after it.
    [[nodiscard]] bool is_on() const { return walk_.is_on(); }
    [[nodiscard]] std::optional<WalkGoal::Place> destination() const { return walk_.destination(); }

private:
    void press(const Pinch& pinch, const std::optional<WalkGoal>& goal, const PlayerStance& in_world);
    void let_go();
    [[nodiscard]] WalkInput walk(const PlayerStance& in_world, std::span<const AvatarPose> people,
                                 float seconds);
    /// How much is left of the walk after letting go, from 1 to 0.
    [[nodiscard]] float coasting() const;

    WalkTo walk_;
    bool may_run_ = false;
    /// 0 while no hand pinches.
    std::uint32_t pinch_ = 0;
    /// Until the pinch is held long enough.
    std::optional<WalkGoal> waiting_;
    float start_seconds_ = 0.0F;
    bool runs_ = false;
    bool was_standing_ = true;
    bool was_tap_ = false;
    float held_seconds_ = 0.0F;
    float released_seconds_ = 0.0F;
    float walked_seconds_ = 0.0F;
};

}  // namespace vw::client
