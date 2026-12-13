#include <VWClientCore/World/PoseSender.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using namespace body;

/// A little less than a tenth of a second, so that a poll that comes early is not one late.
constexpr double kMovingSeconds = 0.095;
constexpr double kStillSeconds = 0.5;

constexpr float kSeenMetres = 0.01F;
constexpr float kSeenTurn = degrees(2.0F);
constexpr float kSeenBend = degrees(6.0F);

bool has_turned(const Rotation& a, const Rotation& b) {
    const auto same = std::abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return same < std::cos(kSeenTurn / 2.0F);
}

bool has_moved(const std::optional<avatar::TrackedHand>& a, const std::optional<avatar::TrackedHand>& b) {
    if (!a || !b) {
        return a.has_value() != b.has_value();
    }
    const bool has_bent = !std::ranges::equal(a->fingers, b->fingers, [](float one, float other) {
        return std::abs(one - other) < kSeenBend;
    });
    return has_bent || length(a->wrist - b->wrist) > kSeenMetres || has_turned(a->turn, b->turn);
}

bool has_moved(const avatar::TrackedBody& a, const avatar::TrackedBody& b) {
    return std::abs(shortest_turn(a.yaw, b.yaw)) > kSeenTurn || length(a.eyes - b.eyes) > kSeenMetres ||
           has_turned(a.head, b.head) || has_moved(a.left, b.left) || has_moved(a.right, b.right);
}

}  // namespace

const avatar::TrackedBody* PoseSender::next(const std::optional<avatar::TrackedBody>& body, double now) {
    if (!body) {
        sent_.reset();
        return nullptr;
    }
    if (sent_) {
        const auto wait = has_moved(*sent_, *body) ? kMovingSeconds : kStillSeconds;
        if (now - sent_at_ < wait) {
            return nullptr;
        }
    }
    sent_ = body;
    sent_at_ = now;
    return &*sent_;
}

}  // namespace vw::client
