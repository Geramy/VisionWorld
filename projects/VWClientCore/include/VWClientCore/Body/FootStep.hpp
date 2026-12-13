#pragma once

#include <VWClientCore/Body/Gait.hpp>
#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// One foot on its way: planted at a place in the world, where it stays whatever the
/// body does, or swinging to the next.
class FootStep {
public:
    /// A place on the ground. Its height does not count.
    struct Print {
        avatar::Vector3 place;
        /// Where the toes point, as BodyPlace::turn().
        float turn = 0.0F;
    };

    /// How the foot is held at this moment.
    struct Moment {
        Print print;
        /// Above the ground, in metres of a life-size person.
        float lift = 0.0F;
        /// Turned about the ball of the foot with the heel up, or, below 0, about the
        /// heel with the toes up.
        float roll = 0.0F;
        /// How far the toes stay behind on the ground.
        float toes = 0.0F;
        /// How much of the body it carries, or is about to, from 0 to 1.
        float load = 1.0F;
        bool is_down = true;
    };

    void plant(const Print& print);
    void lift_off();
    /// It stays where it is in a scene that begins somewhere else.
    void carry(const SceneMove& move) { now_.place = move(now_.place); }

    /// Moves on a foot that is in the air by a share of its way. It comes down at `goal`.
    void swing(float share, const Print& goal);

    [[nodiscard]] bool is_down() const { return is_down_; }
    [[nodiscard]] const Print& print() const { return now_; }

    /// `on_ground` goes from 0, as the foot comes down, to 1, as it leaves. It only
    /// counts for a foot that is down. `strength` is 1 for a whole step.
    [[nodiscard]] Moment moment(const Gait& gait, float on_ground, float strength) const;

private:
    bool is_down_ = true;
    Print now_;
    float progress_ = 0.0F;
};

}  // namespace vw::client
