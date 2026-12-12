#include <VWClientCore/View/EdgeFade.hpp>

#include <VWClientCore/Movement/Pace.hpp>

#include <algorithm>

namespace vw::client {

void EdgeFade::follow(float metres_per_second, float seconds) {
    constexpr float kFadeSeconds = 0.3F;
    const auto wanted = std::min(metres_per_second / Pace::kNormalWalk, 1.0F);
    const auto most = seconds / kFadeSeconds;
    along_ += std::clamp(wanted - along_, -most, most);
}

float EdgeFade::amount() const {
    return along_ * along_ * (3.0F - 2.0F * along_);
}

}  // namespace vw::client
