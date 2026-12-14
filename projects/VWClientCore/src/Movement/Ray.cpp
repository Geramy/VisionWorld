#include <VWClientCore/Movement/Ray.hpp>

#include <cmath>

namespace vw::client {

Ray Ray::ahead_of(const HeadPose& head) {
    const auto level = std::cos(head.pitch);
    return {{head.x, head.y, head.z},
            {-std::sin(head.yaw) * level, std::sin(head.pitch), -std::cos(head.yaw) * level}};
}

float Ray::metres_ahead_of(const HeadPose& head) const {
    return (origin.x() - head.x) * direction.x() + (origin.y() - head.y) * direction.y() +
           (origin.z() - head.z) * direction.z();
}

Ray Ray::from_eyes(const HeadPose& head) const {
    const auto back = metres_ahead_of(head);
    return {{origin.x() - direction.x() * back, origin.y() - direction.y() * back,
             origin.z() - direction.z() * back},
            direction};
}

}  // namespace vw::client
