#pragma once

#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// How far somebody is still shown from where they are, after a wrong guess. It shrinks to
/// nothing without a jerk.
class FadingError {
public:
    /// Starts over with what they are off by, and how fast that grows.
    void begin(const avatar::Vector3& metres, const avatar::Vector3& metres_per_second);
    void advance(float seconds) { age_seconds_ += seconds; }

    [[nodiscard]] avatar::Vector3 metres() const;
    [[nodiscard]] avatar::Vector3 metres_per_second() const;

private:
    avatar::Vector3 metres_{};
    avatar::Vector3 metres_per_second_{};
    float lasts_seconds_ = 0.0F;
    float age_seconds_ = 0.0F;
};

}  // namespace vw::client
