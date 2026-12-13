#include <VWClientCore/Movement/HandPlaces.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::client {

Hand HandPlaces::hand_at(float x, float y, float z) const {
    // The system says only roughly where a pinch is. A hand out of sight may be the one, so
    // the other must then be closer.
    const float reach_metres = left && right ? 0.2F : 0.1F;
    constexpr float kSureMetres = 0.03F;
    const auto metres_to = [&](const std::optional<wire::Vec3>& tips) {
        return tips ? std::hypot(x - tips->x(), y - tips->y(), z - tips->z())
                    : std::numeric_limits<float>::infinity();
    };
    const auto to_left = metres_to(left);
    const auto to_right = metres_to(right);
    if (std::min(to_left, to_right) > reach_metres || std::abs(to_left - to_right) < kSureMetres) {
        return Hand::Unknown;
    }
    return to_left < to_right ? Hand::Left : Hand::Right;
}

}  // namespace vw::client
