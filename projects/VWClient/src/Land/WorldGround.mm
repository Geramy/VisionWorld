#include <VWClient/Land/WorldGround.hpp>

#include <utility>

namespace vw::client {

bool WorldGround::update(const wire::WorldPosition& here) {
    constexpr float kReachMetres = 64.0F;
    if (!waiting_ || waiting_->land.visit != visit_) {
        return false;
    }
    const bool is_other = shown_ == nullptr;
    if (is_other && !waiting_->land.reaches(here, kReachMetres)) {
        return false;
    }
    shown_ = std::exchange(waiting_, nullptr);
    ++land_number_;
    ground_ = LandGround{shown_->land.chunks, origin_};
    return is_other;
}

}  // namespace vw::client
