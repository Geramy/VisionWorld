#include <VWClient/Land/WorldGround.hpp>

#include <utility>

namespace vw::client {

bool WorldGround::update(float x, float z) {
    constexpr float kReachMetres = 64.0F;
    if (!waiting_ || waiting_->ground.land().visit != visit_) {
        return false;
    }
    const bool is_other = shown_ == nullptr;
    if (is_other && !waiting_->ground.land().reaches(x, z, kReachMetres)) {
        return false;
    }
    shown_ = std::exchange(waiting_, nullptr);
    ++land_number_;
    return is_other;
}

}  // namespace vw::client
