#include <VWClientCore/Body/RealHands.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kPatienceSeconds = 1.0F;

/// Well within what the player sees. Near the edge a hand may just have gone out of it.
bool is_in_sight(const BodyUnderHead::Head& head, const avatar::Vector3& hand) {
    const auto way = hand - head.eyes;
    const auto ahead = head.turn.turn({0.0F, 0.0F, -1.0F});
    return body::dot(way, ahead) > std::cos(body::degrees(30.0F)) * body::length(way);
}

}  // namespace

void RealHands::advance(const BodyUnderHead::Head& head, const BodyUnderHead::Hands& hands, float seconds) {
    const auto follow = [&](Hand& hand, const std::optional<HandJoints>& seen) {
        if (seen) {
            hand = {.last_seen = seen->wrist};
        } else if (hand.last_seen && is_in_sight(head, *hand.last_seen)) {
            hand.missed_seconds += seconds;
        } else {
            hand = {};
        }
    };
    follow(hands_[0], hands.left);
    follow(hands_[1], hands.right);
}

bool RealHands::are_missed() const {
    return std::ranges::any_of(hands_, [](const Hand& hand) { return hand.missed_seconds > kPatienceSeconds; });
}

}  // namespace vw::client
