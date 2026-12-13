#include <VWClientCore/View/PagePlace.hpp>

#include <cmath>
#include <format>
#include <numbers>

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

bool PagePlace::is_hung_up(const wire::Vec3& middle) {
    constexpr float kAtTheFeet = 0.5F;
    return std::hypot(middle.x(), middle.y(), middle.z()) > kAtTheFeet;
}

bool PagePlace::is_before(float aside) const {
    constexpr float kNearest = 0.3F;
    constexpr float kFarthest = 4.0F;
    const auto away = std::hypot(metres_ahead, metres_right);
    return away > kNearest && away < kFarthest &&
           std::abs(std::atan2(metres_right, metres_ahead)) <= aside;
}

bool PagePlace::is_in_front() const {
    constexpr float kAside = 35 * std::numbers::pi_v<float> / 180;
    constexpr float kTangentOf30 = 0.58F;
    return is_before(kAside) && std::abs(metres_up) < kTangentOf30 * metres_ahead;
}

std::string PagePlace::in_words() const {
    return std::format("{:.2f} m {}, {:.2f} m to the {} and {:.2f} m {} the eyes", std::abs(metres_ahead),
                       metres_ahead < 0.0F ? "behind" : "ahead", std::abs(metres_right),
                       metres_right < 0.0F ? "left" : "right", std::abs(metres_up),
                       metres_up < 0.0F ? "below" : "above");
}

}  // namespace vw::client
