#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace vw::client {

/// Adds up how long frames took, and says how it went in one line.
class FrameTally {
public:
    /// A frame the player sees at `shown_at`, with the processor's work for it. All
    /// times are in seconds.
    void add_frame(double shown_at, double cpu_seconds);

    /// What the graphics chip did for a frame. `is_late` when it was not ready in
    /// time.
    void add_gpu(double seconds, bool is_late);

    /// The next frame does not follow on the last one.
    void pause() { is_paused_ = true; }

    [[nodiscard]] std::size_t frame_count() const { return cpu_.size(); }
    [[nodiscard]] double refresh_hz() const;
    /// Times that the display had to show the picture before once more. Frames that
    /// always take too long lower refresh_hz() instead.
    [[nodiscard]] std::size_t missed_count() const;
    /// In seconds, from one frame to the next.
    [[nodiscard]] double longest_gap() const { return percentile(gaps_, 1.0); }
    [[nodiscard]] std::size_t late_count() const { return late_count_; }

    [[nodiscard]] std::string summary() const;

    /// The value that `share` of all values do not exceed. 0 without values.
    [[nodiscard]] static double percentile(std::vector<double> values, double share);

private:
    [[nodiscard]] double usual_gap() const { return percentile(gaps_, 0.5); }

    std::vector<double> cpu_;
    std::vector<double> gpu_;
    std::vector<double> gaps_;
    double last_shown_at_ = 0.0;
    std::size_t late_count_ = 0;
    bool is_paused_ = true;
};

}  // namespace vw::client
