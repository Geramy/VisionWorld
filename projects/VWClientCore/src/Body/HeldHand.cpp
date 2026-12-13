#include <VWClientCore/Body/HeldHand.hpp>

namespace vw::client {
namespace {

/// The cameras lose a hand for a frame or two behind the other one.
constexpr float kStaySeconds = 0.35F;
constexpr float kSinkSeconds = 0.8F;
constexpr float kRiseSeconds = 0.3F;
constexpr float kMeetSeconds = 0.18F;

}  // namespace

avatar::TrackedHand HeldHand::mix(const avatar::TrackedHand& a, const avatar::TrackedHand& b, float share) {
    avatar::TrackedHand mixed{.wrist = body::mix(a.wrist, b.wrist, share),
                              .turn = body::mix(a.turn, b.turn, share),
                              .to_elbow = body::mix(a.to_elbow, b.to_elbow, share)};
    for (std::size_t i = 0; i < mixed.fingers.size(); ++i) {
        mixed.fingers[i] = std::lerp(a.fingers[i], b.fingers[i], share);
    }
    return mixed;
}

void HeldHand::advance(const std::optional<avatar::TrackedHand>& seen, float seconds) {
    if (!seen) {
        unseen_seconds_ += seconds;
        if (unseen_seconds_ > kStaySeconds) {
            share_ = std::max(share_ - seconds / kSinkSeconds, 0.0F);
        }
        return;
    }
    if (unseen_seconds_ > 0.0F || share_ == 0.0F) {
        // Out of rest it rises anyway, and need not start from where it was long ago.
        found_at_ = share_ > 0.0F ? shown_ : *seen;
        seen_seconds_ = 0.0F;
        unseen_seconds_ = 0.0F;
    }
    seen_seconds_ += seconds;
    share_ = std::min(share_ + seconds / kRiseSeconds, 1.0F);
    const auto met = body::smooth(0.0F, kMeetSeconds, seen_seconds_);
    shown_ = met < 1.0F ? mix(found_at_, *seen, met) : *seen;
}

}  // namespace vw::client
