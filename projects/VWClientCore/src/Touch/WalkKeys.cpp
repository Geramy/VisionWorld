#include <VWClientCore/Touch/WalkKeys.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

WalkInput WalkKeys::read() const {
    const auto right = is_down(WalkKey::Right) - is_down(WalkKey::Left);
    const auto forward = is_down(WalkKey::Forward) - is_down(WalkKey::Back);
    const auto length = std::max(std::hypot(right, forward), 1.0F);
    return {.right = right / length, .forward = forward / length, .run = is_down(WalkKey::Run)};
}

}  // namespace vw::client
