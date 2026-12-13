#pragma once

#include <VWPairing/Mode/PhoneMode.hpp>
#include <VWPairing/Mode/SteadySighting.hpp>

namespace vw::pairing {

/// Decides whether the phone plays by itself or helps the person's glasses. Once it has
/// decided, only the person changes it. All times are in seconds.
class ModeChooser {
public:
    /// Glasses that are there answer well within this.
    static constexpr double kLookFor = 3.0;

    explicit ModeChooser(double now = 0.0) : started_at_(now) {}

    void see(Glasses glasses, double now);
    void permit(NetworkPermission permission);
    /// Call it a few times a second.
    void advance(double now);

    /// The person says what they want. It holds until the app closes, whatever is seen.
    void choose(PhoneMode mode);
    /// They take what offer() has, or not now.
    void accept();
    void decline();

    [[nodiscard]] PhoneMode mode() const { return mode_; }
    [[nodiscard]] PhoneOffer offer() const;
    /// True while a sentence should say how to let the app look for the glasses.
    [[nodiscard]] bool explains_permission() const {
        return permission_ == NetworkPermission::Refused;
    }

private:
    [[nodiscard]] PhoneOffer wanted_offer() const;
    void settle(double now);

    double started_at_;
    SteadySighting sighting_;
    NetworkPermission permission_ = NetworkPermission::Unknown;
    PhoneMode mode_ = PhoneMode::Looking;
    /// Comes back when the situation has changed in between.
    PhoneOffer declined_ = PhoneOffer::None;
    bool is_chosen_by_hand_ = false;
};

}  // namespace vw::pairing
