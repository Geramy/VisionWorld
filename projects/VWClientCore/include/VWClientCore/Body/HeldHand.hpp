#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Avatar/TrackedHand.hpp>

#include <optional>

namespace vw::client {

/// One hand that the cameras see now and then. When they lose it, it stays for a moment and
/// then sinks softly to where it would be without them.
class HeldHand {
public:
    /// `seen` is empty while nobody sees it.
    void advance(const std::optional<avatar::TrackedHand>& seen, float seconds);

    /// How much of it counts, from 0 to 1.
    [[nodiscard]] float share() const { return body::smooth(0.0F, 1.0F, share_); }
    /// Only of use while share() is not 0.
    [[nodiscard]] const avatar::TrackedHand& hand() const { return shown_; }

    /// Between two hands.
    [[nodiscard]] static avatar::TrackedHand mix(const avatar::TrackedHand& a, const avatar::TrackedHand& b,
                                                 float share);

private:
    avatar::TrackedHand shown_;
    /// Where it was when it came back, as it may be elsewhere now.
    avatar::TrackedHand found_at_;
    float share_ = 0.0F;
    float unseen_seconds_ = 0.0F;
    float seen_seconds_ = 0.0F;
};

}  // namespace vw::client
