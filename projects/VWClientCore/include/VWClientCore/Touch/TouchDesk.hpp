#pragma once

#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Options/HoldStill.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>
#include <VWClientCore/Touch/ThumbStick.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Decides what each finger on the screen is for. The thumb on the stick walks, others turn
/// the view. One that keeps still, or began on something in the view, is a pinch to the
/// rest of the app.
class TouchDesk {
public:
    /// A finger that keeps still on glass moves less than this.
    static constexpr float kStillPoints = 12.0F;
    static constexpr double kLongSeconds = HoldStill::kHoldSeconds + 0.1;
    /// How far in front of the eye fingers pinch.
    static constexpr float kPinchMetres = 0.5F;

    /// `eye` must outlive this.
    explicit TouchDesk(ScreenEye& eye) : eye_(eye) {}

    /// What a finger comes down on.
    enum class On {
        View,
        /// A button, a map or a row of options.
        Thing,
        /// The view, like a right click: a pinch long enough to show options, however soon
        /// the finger is gone.
        ViewForOptions
    };
    /// Where the stick is drawn. Without one, as on a computer, no finger walks.
    void place_stick(const ScreenSpot& middle) { stick_place_ = middle; }
    void begin(std::int64_t finger, const ScreenSpot& spot, On on);
    void move(std::int64_t finger, const ScreenSpot& spot);
    void end(std::int64_t finger);

    [[nodiscard]] const ThumbStick& stick() const { return stick_; }

    /// Calls `tell(PinchUpdate)` for every pinch, also those that just ended. Once a frame, as
    /// a hand without news counts as gone.
    template <typename Tell>
    void report(double seconds, const Tell& tell) {
        for (auto& finger : fingers_) {
            if (finger && finger->pinch != PinchState::None) {
                // A quick tap is over before anyone heard of it.
                if (!finger->is_told) {
                    finger->told_at = seconds;
                }
                const bool is_held = finger->pinch == PinchState::Held || !finger->is_told ||
                                     (finger->is_long && seconds - finger->told_at < kLongSeconds);
                tell(pinch_of(*finger, is_held, seconds));
                finger->is_told = true;
                if (!is_held) {
                    finger->pinch = PinchState::None;
                }
            }
            if (finger && finger->is_gone && finger->pinch == PinchState::None) {
                finger.reset();
            }
        }
    }

private:
    enum class Role { Walk, Look, Thing };
    enum class PinchState { None, Held, Ending };

    struct Finger {
        std::int64_t id = 0;
        Role role = Role::Look;
        Hand hand = Hand::Unknown;
        ScreenSpot first;
        ScreenSpot now;
        Ray ray;
        PinchState pinch = PinchState::None;
        bool is_told = false;
        double told_at = 0.0;
        bool is_long = false;
        bool is_gone = false;
    };

    [[nodiscard]] Finger* find(std::int64_t id);
    [[nodiscard]] bool walks(const ScreenSpot& spot) const;
    [[nodiscard]] PinchUpdate pinch_of(const Finger& finger, bool is_held,
                                       double seconds) const;

    ScreenEye& eye_;
    std::optional<ScreenSpot> stick_place_;
    ThumbStick stick_;
    std::array<std::optional<Finger>, 3> fingers_;
};

}  // namespace vw::client
