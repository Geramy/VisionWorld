#pragma once

#include <VWClientCore/Movement/Heading.hpp>

namespace vw::client {

/// How high the neck is. The eyes go up and down when someone nods or looks up, and
/// the neck does not.
class NeckHeight {
public:
    /// Roughly from the joint at the top of the neck to the eyes.
    static constexpr float kForwardMetres = 0.10F;
    static constexpr float kUpMetres = 0.11F;

    [[nodiscard]] static float of(float eye_height, const Direction& forward, const Direction& up) {
        return eye_height - kForwardMetres * forward.y - kUpMetres * up.y;
    }

    /// How high the eyes of someone are who looks straight ahead.
    [[nodiscard]] static float eyes_over(float neck) { return neck + kUpMetres; }
};

}  // namespace vw::client
