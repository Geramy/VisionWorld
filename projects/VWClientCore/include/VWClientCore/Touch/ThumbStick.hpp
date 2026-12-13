#pragma once

#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/Touch/ScreenShape.hpp>

#include <optional>

namespace vw::client {

/// A stick that stands at one place, with a knob that goes to the thumb. Pushed beyond its rim
/// it runs.
class ThumbStick {
public:
    static constexpr float kRadiusPoints = 56.0F;
    /// How far from the middle a thumb may come down: a little beside the rim still counts.
    static constexpr float kReachPoints = 68.0F;
    /// A thumb that rests moves about this much.
    static constexpr float kStillPoints = 6.0F;
    /// From the middle, for a full run.
    static constexpr float kRunPoints = 90.0F;

    void begin(const ScreenSpot& middle, const ScreenSpot& thumb) {
        middle_ = middle;
        thumb_ = thumb;
    }
    void move(const ScreenSpot& spot) { thumb_ = spot; }
    void end() { middle_.reset(); }

    [[nodiscard]] WalkInput read() const;

    /// Where the stick stands, while a thumb is on it.
    [[nodiscard]] const std::optional<ScreenSpot>& middle() const { return middle_; }
    /// Where the thumb is, at most on the rim.
    [[nodiscard]] ScreenSpot knob() const;

private:
    std::optional<ScreenSpot> middle_;
    ScreenSpot thumb_;
};

}  // namespace vw::client
