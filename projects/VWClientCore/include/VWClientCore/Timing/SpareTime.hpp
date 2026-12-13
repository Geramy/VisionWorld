#pragma once

namespace vw::client {

/// Says when the graphics chip runs out of time, so that fine details can be left out until it
/// has enough again. It looks at the pictures that are ready too late and not at how long the
/// chip works: that slows its clock until the work fills the time, so it seems busy with any work.
class SpareTime {
public:
    /// A picture is seen at `shown_at`, in seconds.
    void add_frame(double shown_at);
    /// The graphics chip worked so long on a picture of the world, and was ready so long before the
    /// last moment, in seconds. Below 0 is too late.
    void add_picture(double gpu_seconds, double spare_seconds);

    [[nodiscard]] bool is_short() const { return is_short_; }

private:
    /// The share of late pictures. On a headset with 20 others it was 1 to 7 % while the chip
    /// seemed busy for 86 to 89 % of the time, and 10 to 45 % when pictures began later.
    static constexpr double kTooMuch = 0.15;
    static constexpr double kEnough = 0.10;
    static constexpr double kShortestCalm = 5.0;
    static constexpr double kLongestCalm = 320.0;

    void run_short();

    double period_ = 1.0 / 90.0;
    double late_ = 0.0;
    double shown_at_ = 0.0;
    /// Since when there is enough time, and how long that has to last.
    double calm_since_ = 0.0;
    double calm_needed_ = kShortestCalm;
    /// When the details came back last.
    double back_at_ = 0.0;
    bool is_short_ = false;
};

}  // namespace vw::client
