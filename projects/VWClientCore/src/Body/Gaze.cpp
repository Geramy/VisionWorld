#include <VWClientCore/Body/Gaze.hpp>

namespace vw::client {

using namespace body;
using avatar::FaceShape;

namespace {

/// Nobody turns their head further than this for someone.
constexpr float kWidest = degrees(75.0F);
constexpr float kHeadYaw = degrees(55.0F);
constexpr float kHeadPitch = degrees(28.0F);
constexpr float kEyeYaw = degrees(24.0F);
constexpr float kEyePitch = degrees(16.0F);
/// The way of the head; the eyes do the rest.
constexpr float kHeadShare = 0.75F;
constexpr float kHeadSeconds = 0.28F;
constexpr float kEyeSeconds = 0.035F;

}  // namespace

Gaze::Gaze(std::uint64_t person)
    : person_(person), seconds_left_(3.0F * trait(person, 200)) {}

void Gaze::choose(bool is_somebody_near, float effort, float seconds) {
    has_jumped_ = false;
    seconds_left_ -= seconds;
    if (seconds_left_ > 0.0F) {
        return;
    }
    ++count_;
    const auto chance = [this](std::uint32_t number) { return trait(person_, 200 + 8 * count_ + number); };
    is_attentive_ = is_somebody_near && chance(0) < 0.75F;
    seconds_left_ = is_attentive_ ? 2.0F + 4.0F * chance(1) : 0.8F + 2.4F * chance(1);
    // Who walks looks where they go.
    const auto width = 1.0F - 0.7F * effort;
    wander_ = {degrees(50.0F) * (chance(2) - 0.5F) * width, degrees(12.0F) * (chance(3) - 0.6F) * width};
    has_jumped_ = true;
}

void Gaze::look_ahead() {
    is_attentive_ = false;
    wander_ = {};
    seconds_left_ = 1.0F;
}

void Gaze::advance(const std::optional<Vector3>& somebody, float effort, float seconds) {
    auto goal = wander_;
    bool is_near = false;
    if (somebody) {
        const Direction there{std::atan2(somebody->x, somebody->z),
                              std::atan2(somebody->y, std::hypot(somebody->x, somebody->z))};
        is_near = std::abs(there.yaw) < kWidest;
        if (is_near && is_attentive_) {
            goal = there;
        }
    }
    choose(is_near, effort, seconds);

    const auto follow = share_of_way(seconds, kHeadSeconds);
    head_.yaw += (std::clamp(goal.yaw * kHeadShare, -kHeadYaw, kHeadYaw) - head_.yaw) * follow;
    head_.pitch += (std::clamp(goal.pitch * kHeadShare, -kHeadPitch, kHeadPitch) - head_.pitch) * follow;
    const auto jump = share_of_way(seconds, kEyeSeconds);
    eyes_.yaw += (std::clamp(goal.yaw - head_.yaw, -kEyeYaw, kEyeYaw) - eyes_.yaw) * jump;
    eyes_.pitch += (std::clamp(goal.pitch - head_.pitch, -kEyePitch, kEyePitch) - eyes_.pitch) * jump;
}

void Gaze::write_eyes_to(avatar::BodyPose& pose) const {
    // How far each shape turns an eye: see the drives of the skeleton.
    constexpr auto kAcross = degrees(25.0F);
    constexpr auto kUp = degrees(18.0F);
    constexpr auto kDown = degrees(20.0F);
    pose.set_face(FaceShape::EyeLookOutLeft, eyes_.yaw / kAcross);
    pose.set_face(FaceShape::EyeLookInRight, eyes_.yaw / kAcross);
    pose.set_face(FaceShape::EyeLookInLeft, -eyes_.yaw / kAcross);
    pose.set_face(FaceShape::EyeLookOutRight, -eyes_.yaw / kAcross);
    for (const auto shape : {FaceShape::EyeLookUpLeft, FaceShape::EyeLookUpRight}) {
        pose.set_face(shape, eyes_.pitch / kUp);
    }
    for (const auto shape : {FaceShape::EyeLookDownLeft, FaceShape::EyeLookDownRight}) {
        pose.set_face(shape, -eyes_.pitch / kDown);
    }
}

}  // namespace vw::client
