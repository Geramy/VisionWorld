#pragma once

namespace vw::client {

/// Says when the graphics chip runs out of time, so that fine details can be left out until it
/// has enough again. It looks at how long the chip works and not at pictures that come late,
/// as those have other reasons too.
class SpareTime {
public:
    /// A picture is seen at `shown_at`, in seconds.
    void add_frame(double shown_at);
    /// How long the graphics chip worked on a picture of the world, in seconds.
    void add_gpu(double seconds);

    [[nodiscard]] bool is_short() const { return is_short_; }

private:
    /// As a share of the time from one picture to the next. Both are guesses.
    static constexpr double kTooMuch = 0.90;
    static constexpr double kEnough = 0.85;
    static constexpr double kShortestCalm = 5.0;
    static constexpr double kLongestCalm = 320.0;

    void run_short();

    double period_ = 1.0 / 90.0;
    double load_ = 0.0;
    double shown_at_ = 0.0;
    /// Since when there is enough time, and how long that has to last.
    double calm_since_ = 0.0;
    double calm_needed_ = kShortestCalm;
    /// When the details came back last.
    double back_at_ = 0.0;
    bool is_short_ = false;
};

}  // namespace vw::client
