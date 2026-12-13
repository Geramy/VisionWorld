#include <VWClientCore/View/PagePlace.hpp>

#include <cmath>
#include <format>

namespace vw::client {

PagePlace PagePlace::of(const wire::Vec3& middle, const HeadPose& head) {
    const auto x = middle.x() - head.x;
    const auto z = middle.z() - head.z;
    const auto sin = std::sin(head.yaw);
    const auto cos = std::cos(head.yaw);
    return {.metres_ahead = -x * sin - z * cos,
            .metres_right = x * cos - z * sin,
            .metres_up = middle.y() - head.y};
}

bool PagePlace::is_in_front() const {
    constexpr float kNearest = 0.4F;
    constexpr float kFarthest = 4.0F;
    /// The tangents of 35 and 30 degrees.
    constexpr float kAside = 0.7F;
    constexpr float kAboveOrBelow = 0.58F;
    return metres_ahead > kNearest && metres_ahead < kFarthest &&
           std::abs(metres_right) < kAside * metres_ahead &&
           std::abs(metres_up) < kAboveOrBelow * metres_ahead;
}

std::string PagePlace::in_words() const {
    return std::format("{:.2f} m {}, {:.2f} m to the {} and {:.2f} m {} the eyes", std::abs(metres_ahead),
                       metres_ahead < 0.0F ? "behind" : "ahead", std::abs(metres_right),
                       metres_right < 0.0F ? "left" : "right", std::abs(metres_up),
                       metres_up < 0.0F ? "below" : "above");
}

}  // namespace vw::client
