#include <VWClientCore/Movement/HeldPinches.hpp>

namespace vw::client {

HeldPinches HeldPinches::from_eyes(const HeadPose& head) const {
    auto all = *this;
    for (auto* held : {&all.walking, &all.other}) {
        if (auto& pinch = *held; pinch && pinch->ray) {
            pinch->ray_began_ahead = pinch->ray->metres_ahead_of(head);
            pinch->ray = pinch->ray->from_eyes(head);
        }
    }
    return all;
}

}  // namespace vw::client
