#include <VWClient/Land/WorldGround.hpp>

#include <utility>

namespace vw::client {

bool WorldGround::update(float x, float z) {
    constexpr float kReachMetres = 64.0F;
    if (!waiting_) {
        return false;
    }
    const auto& next = waiting_->ground.land();
    const bool is_other = !shown_ || shown_->ground.land().visit != next.visit;
    if (is_other && !next.reaches(x, z, kReachMetres)) {
        return false;
    }
    shown_ = std::exchange(waiting_, nullptr);
    return is_other;
}

}  // namespace vw::client
