#include <VWClientCore/Movement/Ray.hpp>

namespace vw::client {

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
