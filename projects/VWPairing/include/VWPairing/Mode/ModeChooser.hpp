#pragma once

#include <VWPairing/Mode/PhoneMode.hpp>
#include <VWPairing/Mode/SteadySighting.hpp>

namespace vw::pairing {

/// Decides whether the phone plays by itself or helps the person's glasses. It follows the
/// glasses as they come and go, but never while the person is busy. All times are in seconds.
class ModeChooser {
public:
    /// Glasses that are there answer well within this.
    static constexpr double kLookFor = 3.0;

    explicit ModeChooser(double now = 0.0) : started_at_(now) {}

    void see(Glasses glasses, double now);
    void permit(NetworkPermission permission);
    /// Call it a few times a second.
    void advance(double now);

    /// They are in the world, or at something else that must not vanish under their hands.
    void hold(bool is_busy, double now);
    /// They want to play here, even with their glasses there. It counts until the glasses come
    /// anew.
    void play();
    /// They have just paired their glasses, which connect a moment later.
    void pair(double now);
    /// They do not want to pair the glasses that are there.
    void decline() { has_declined_ = true; }

    [[nodiscard]] PhoneMode mode() const { return mode_; }
    [[nodiscard]] bool offers_to_pair() const {
        return sighting_.glasses() == Glasses::Unpaired && !has_declined_;
    }
    /// True while a sentence should say how to let the app look for the glasses.
    [[nodiscard]] bool explains_permission() const {
        return permission_ == NetworkPermission::Refused;
    }

private:
    void settle(double now);

    double started_at_;
    SteadySighting sighting_;
    NetworkPermission permission_ = NetworkPermission::Unknown;
    PhoneMode mode_ = PhoneMode::Looking;
    bool were_there_ = false;
    bool is_busy_ = false;
    bool wants_to_play_ = false;
    bool has_declined_ = false;
};

}  // namespace vw::pairing
