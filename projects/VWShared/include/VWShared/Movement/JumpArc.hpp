#pragma once

#include <cmath>

namespace vw {

/// How high a jump goes, and when. Gravity is the same for everyone, so a giant
/// jumps higher and stays up longer.
class JumpArc {
public:
    /// For someone of life size: a little more than people really manage.
    static constexpr float kMetres = 0.75F;
    static constexpr float kGravity = 9.81F;

    struct Extra {
        float first_seconds;
        float second_seconds;
    };

    /// How high the feet get above the place where they left the ground.
    [[nodiscard]] static constexpr float height(float scale) { return kMetres * scale; }

    /// From leaving the ground to coming down at the same height.
    [[nodiscard]] static float seconds(float scale) { return 2.0F * speed(scale) / kGravity; }

    /// Where the feet are after `seconds`. Goes on below the start, for someone who
    /// jumps off an edge.
    [[nodiscard]] static float height_at(float seconds, float scale) {
        return (speed(scale) - 0.5F * kGravity * seconds) * seconds;
    }

    /// How fast they rise then, in metres a second.
    [[nodiscard]] static float speed_at(float seconds, float scale) {
        return speed(scale) - kGravity * seconds;
    }

private:
    [[nodiscard]] static float speed(float scale) {
        return std::sqrt(2.0F * kGravity * height(scale));
    }
};

}  // namespace vw
