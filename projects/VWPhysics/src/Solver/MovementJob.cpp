#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Solver/MovementJob.hpp>

namespace vw::physics {

void MovementJob::work(const Share& share) const {
    const auto is_below = [](const BodyMotion& motion, float speed) {
        return motion.speed.dot(motion.speed) < speed * speed &&
               motion.spin.dot(motion.spin) < speed * speed;
    };
    for (auto i = share.first; i < share.last; ++i) {
        const auto slot = slots[i];
        auto& stand = stands[slot];
        auto& flight = flights[slot];
        if (bodies[slot].is_waiting) {
            flight.still_for += seconds;
            continue;
        }
        auto motion = motions[i + 1];
        if (!bodies[slot].is_free()) {
            // It is now where it was led to, and stays there until it is led on.
            motion.moved = motion.speed * seconds;
            motion.turned = motion.spin * seconds;
            motion.speed = {};
            motion.spin = {};
        } else if (is_solved[i + 1] == 0) {
            const auto& gain = gains[slot];
            motion.moved = (motion.speed + gain.speed * (0.5F * seconds)) * seconds;
            motion.speed += gain.speed * seconds;
            motion.spin += gain.spin * seconds;
            motion.turned = motion.spin * seconds;
        }
        stand.place = moved_on(stand.place, motion.moved);
        stand.turn = stand.turn.turned_by(motion.turned);
        flight.speed = motion.speed;
        flight.spin = motion.spin;
        if (is_below(motion, still_speed)) {
            flight.still_for += seconds;
        } else if (is_solved[i + 1] != 0 && !gains[slot].is_pushed &&
                   is_below(motion, creep_speed)) {
            flight.still_for += seconds / creep_times_later;
        } else {
            flight.still_for = 0.0F;
        }
    }
}

}  // namespace vw::physics
