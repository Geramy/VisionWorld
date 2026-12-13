#include <VWClientCore/Body/BodyUnderHead.hpp>

#include <VWClientCore/Jump/NeckHeight.hpp>
#include <VWClientCore/Movement/Heading.hpp>

namespace vw::client {

using namespace body;

namespace {

/// Nobody gets this far in one frame: the headset has found itself elsewhere.
constexpr float kJumpMetres = 1.0F;

/// Further than this nobody keeps their shoulders while they look aside.
constexpr float kMostAside = degrees(50.0F);
/// This far only for a moment.
constexpr float kLongAside = degrees(22.0F);
constexpr float kMomentSeconds = 1.6F;
constexpr float kAhead = degrees(5.0F);
constexpr float kTurnSeconds = 0.28F;
/// Who walks further round than this goes sideways or backwards.
constexpr float kSideways = degrees(60.0F);

/// From the hips to the top of the neck.
constexpr float kBack = 0.62F;
/// The neck is never quite above the hips.
constexpr float kLoose = 0.07F;
constexpr float kStepSeconds = 0.12F;
constexpr float kSettleSeconds = 1.5F;
constexpr float kWalkSeconds = 0.25F;

Vector3 neck_of(const BodyUnderHead::Head& head) {
    return head.eyes - head.turn.turn({0.0F, NeckHeight::kUpMetres, -NeckHeight::kForwardMetres});
}

float yaw_of(const Rotation& turn) {
    const auto forward = turn.turn({0.0F, 0.0F, -1.0F});
    const auto up = turn.turn({0.0F, 1.0F, 0.0F});
    return Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z});
}

/// How far somebody bows whose neck has come down by so much.
float lean_for(float metres_down) {
    const auto up = std::clamp(kBack - metres_down, 0.35F * kBack, kBack);
    return std::sqrt(kBack * kBack - up * up);
}

}  // namespace

void BodyUnderHead::turn(float head_yaw, const Moment& moment) {
    if (moment.walks_towards) {
        auto way = shortest_turn(head_yaw, *moment.walks_towards);
        if (std::abs(way) > kPi / 2.0F) {
            way = shortest_turn(0.0F, way + kPi);
        }
        const auto goal = head_yaw + std::clamp(way, -kSideways, kSideways);
        yaw_ += shortest_turn(yaw_, goal) * share_of_way(moment.seconds, kTurnSeconds);
        is_turning_ = false;
        aside_seconds_ = 0.0F;
        return;
    }
    const auto aside = shortest_turn(yaw_, head_yaw);
    aside_seconds_ = std::abs(aside) > kLongAside ? aside_seconds_ + moment.seconds : 0.0F;
    is_turning_ = std::abs(aside) > kMostAside || aside_seconds_ > kMomentSeconds ||
                  (is_turning_ && std::abs(aside) > kAhead);
    if (is_turning_) {
        yaw_ += aside * share_of_way(moment.seconds, kTurnSeconds);
    }
    yaw_ = std::remainder(yaw_, kFullTurn);
}

void BodyUnderHead::step(const Vector3& neck, const Moment& moment) {
    const Vector3 way{neck.x - place_.x, 0.0F, neck.z - place_.z};
    const auto metres = length(way);
    if (metres <= 0.0F) {
        return;
    }
    const auto lean = lean_for(moment.usual_eyes - NeckHeight::kUpMetres - neck.y);
    auto goes = 0.0F;
    if (moment.walks_towards) {
        goes = metres * share_of_way(moment.seconds, kWalkSeconds);
    } else {
        // Upright again, the body ends up below the head by and by.
        goes = std::max(metres - lean, 0.0F) * share_of_way(moment.seconds, kSettleSeconds);
        goes += std::max(metres - lean - kLoose, 0.0F) * share_of_way(moment.seconds, kStepSeconds);
    }
    place_ = place_ + way * (std::min(goes, metres) / metres);
}

void BodyUnderHead::advance(const Moment& moment) {
    const auto neck = neck_of(moment.head);
    const auto head_yaw = yaw_of(moment.head.turn);
    if (!is_found_ || std::hypot(neck.x - place_.x, neck.z - place_.z) > kJumpMetres) {
        is_found_ = true;
        place_ = {neck.x, 0.0F, neck.z};
        yaw_ = head_yaw;
        return;
    }
    turn(head_yaw, moment);
    step(neck, moment);
}

avatar::TrackedBody BodyUnderHead::body(const Head& head, const Hands& hands, float lift) const {
    // The skeleton looks along z.
    const auto half = about_y(kPi);
    const auto turn = about_y(yaw_) * half;
    const auto below = place_ - Vector3{0.0F, lift, 0.0F};
    const auto seen = [&](const std::optional<HandJoints>& joints, BodyShape::Side side) {
        return joints ? joints->seen_from(below, turn).as_hand(side) : std::nullopt;
    };
    return {.yaw = yaw_,
            .eyes = turn.inverse().turn(head.eyes - below),
            .head = unit(turn.inverse() * head.turn * half),
            .left = seen(hands.left, BodyShape::Side::Left),
            .right = seen(hands.right, BodyShape::Side::Right)};
}

}  // namespace vw::client
