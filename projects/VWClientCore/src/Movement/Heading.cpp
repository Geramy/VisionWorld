#include <VWClientCore/Movement/Heading.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

float Heading::of(const Direction& forward, const Direction& up) {
    // Looking at the sky or at one's feet says little about the map. There the top of
    // the head tells.
    constexpr float kSteepFrom = 0.8F;
    constexpr float kSteepest = 0.95F;
    const auto steep =
        std::clamp((std::abs(forward.y) - kSteepFrom) / (kSteepest - kSteepFrom), 0.0F, 1.0F);
    const auto from_top = -forward.y * steep;
    return std::atan2(-(forward.x + up.x * from_top), -(forward.z + up.z * from_top));
}

}  // namespace vw::client
