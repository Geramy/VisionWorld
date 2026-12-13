#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Solver/MovementJob.hpp>

namespace vw::physics {

void MovementJob::work(const Share& share) const {
    const auto still = still_speed * still_speed;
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
        const bool is_still = motion.speed.dot(motion.speed) < still &&
                              motion.spin.dot(motion.spin) < still;
        flight.still_for = is_still ? flight.still_for + seconds : 0.0F;
    }
}

}  // namespace vw::physics
