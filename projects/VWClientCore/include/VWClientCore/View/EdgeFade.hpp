#pragma once

namespace vw::client {

/// How far the edges of the view have darkened, from 0 to 1. They fade in and out, so
/// that nobody sees them come and go with each change of speed.
class EdgeFade {
public:
    void follow(float metres_per_second, float seconds);
    [[nodiscard]] float amount() const;

private:
    float along_ = 0.0F;
};

}  // namespace vw::client
