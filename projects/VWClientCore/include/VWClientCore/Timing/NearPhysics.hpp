#pragma once

#include <cstdint>
#include <string>

namespace vw::client {

/// How long the physics near the player takes on this device: their own body, one thing in
/// their hand and loose things within 12 m, of which every second one is kept awake.
class NearPhysics {
public:
    struct Times {
        double median = 0.0;
        double slow = 0.0;
        double worst = 0.0;
    };
    struct Result {
        std::uint32_t things = 0;
        /// On average.
        double awake = 0.0;
        /// Milliseconds for one step, for the questions of the own body in it, and for going
        /// back by six steps and playing them again.
        Times step;
        Times body;
        Times again;

        [[nodiscard]] std::string line() const;
    };

    /// Plays for so many steps. With `in_real_time` it waits after each one, as in a visit,
    /// where the processor has rests and so may run slower.
    [[nodiscard]] static Result measure(std::uint32_t things, int steps, bool in_real_time);
};

}  // namespace vw::client
