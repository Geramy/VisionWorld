#include <VWFrameTimes/Check/GlassesPlay.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::frame_times {

using namespace client::body;
using avatar::Bone;
using client::PeoplePass;
using client::PlacedAvatar;

namespace {

constexpr double kReached = 1.5;
constexpr double kReturned = 4.5;

/// From 0, the hand beside the hip, to 1, the hand at the glasses.
float share_at(double moment) {
    const auto at = static_cast<float>(moment);
    if (moment < kReached) {
        return smooth(0.0F, 1.3F, at);
    }
    if (moment > kReturned) {
        return 1.0F - smooth(4.8F, 6.0F, at);
    }
    return 1.0F - 0.75F * smooth(1.8F, 2.8F, at) * (1.0F - smooth(3.2F, 4.2F, at));
}

}  // namespace

void GlassesPlay::pose(PlacedAvatar& person, double moment) const {
    constexpr Vector3 kBeside{-0.25F, 0.85F, 0.1F};
    constexpr Vector3 kFace{-0.14F, 1.5F, 0.17F};
    const auto share = share_at(moment);
    avatar::TrackedHand hand;
    hand.wrist = mix(kBeside, kFace, share);
    hand.turn = about_x(-0.3F) * about_z(mix(Vector3{1.4F, 0, 0}, Vector3{-1.3F, 0, 0}, share).x);
    person.tracked = avatar::TrackedBody{.yaw = person.avatar.yaw,
                                         .eyes = {0.0F, avatar::Skeleton::kEyeHeightMetres, 0.06F},
                                         .right = hand};
    person.hangings.clear();
    if (hanging_) {
        person.hangings.push_back(*hanging_);
    }
}

void GlassesPlay::watch(const PeoplePass& pass, PlayerId player, double moment) {
    if (moment >= kReached && moment < kReturned && !hanging_) {
        hanging_ = pass.moved_onto(player, 0, Bone::RightHand);
    } else if (moment >= kReturned && hanging_ && hanging_->bone != Bone::Head) {
        hanging_ = pass.moved_onto(player, 0, Bone::Head);
    }
}

}  // namespace vw::frame_times
