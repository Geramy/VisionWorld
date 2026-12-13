#include <VWScanCore/Guidance/PictureMoment.hpp>

#include <cmath>
#include <numbers>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kFastestWay = 0.35F;
constexpr float kFastestTurn = 25.0F * kDegree;
constexpr double kStillSeconds = 0.15;
constexpr double kBetweenPictures = 0.5;
/// Seen from the middle of the thing. Neighbours then share far more than the 70 percent of
/// the picture that Object Capture asks for.
constexpr float kNewAngle = 12.0F * kDegree;
/// Or so much nearer or further away.
constexpr float kNewDistance = 0.3F;

float length(const Vector3& v) {
    return std::hypot(v.x, v.y, v.z);
}

float angle_between(const Vector3& a, const Vector3& b) {
    const Vector3 across{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    return std::atan2(length(across), a.x * b.x + a.y * b.y + a.z * b.z);
}

float angle_of(const avatar::Rotation& turn) {
    return 2.0F * std::atan2(std::hypot(turn.x, turn.y, turn.z), std::abs(turn.w));
}

}  // namespace

bool PictureMoment::is_now(const Camera& camera) {
    const std::optional<Camera> before = before_;
    before_ = camera;
    const double passed = before ? camera.seconds - before->seconds : 0.0;
    if (!(passed > 0.0)) {
        still_since_ = camera.seconds;
        return false;
    }
    const auto seconds = static_cast<float>(passed);
    is_too_fast_ = length(camera.position - before->position) > kFastestWay * seconds ||
                   angle_of(camera.turn * before->turn.inverse()) > kFastestTurn * seconds;
    if (is_too_fast_) {
        still_since_ = camera.seconds;
        return false;
    }
    return camera.seconds - still_since_ >= kStillSeconds && shows_something_new(camera);
}

bool PictureMoment::shows_something_new(const Camera& camera) const {
    if (!last_picture_) {
        return true;
    }
    if (camera.seconds - last_picture_->seconds < kBetweenPictures) {
        return false;
    }
    const Vector3 now = camera.position - middle_;
    const Vector3 then = last_picture_->position - middle_;
    return angle_between(now, then) > kNewAngle ||
           std::abs(length(now) - length(then)) > kNewDistance * length(then);
}

}  // namespace vw::scan
