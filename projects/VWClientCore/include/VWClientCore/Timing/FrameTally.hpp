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

    /// What the graphics chip did for a frame, and how long before the last moment it was
    /// ready. Below 0 is too late.
    void add_gpu(double seconds, double spare_seconds);
    /// A picture was ready only after the moment for which it was meant, so nobody saw it then.
    void add_unseen() { ++unseen_count_; }

    /// The next frame does not follow on the last one.
    void pause() { is_paused_ = true; }

    [[nodiscard]] std::size_t frame_count() const { return cpu_.size(); }
    /// Pictures that the graphics chip has finished.
    [[nodiscard]] std::size_t gpu_count() const { return gpu_.size(); }
    [[nodiscard]] double refresh_hz() const;
    /// Times that the display had to show the picture before once more. Frames that
    /// always take too long lower refresh_hz() instead.
    [[nodiscard]] std::size_t missed_count() const;
    /// In seconds, from one frame to the next.
    [[nodiscard]] double longest_gap() const { return percentile(gaps_, 1.0); }
    [[nodiscard]] std::size_t late_count() const;
    [[nodiscard]] std::size_t unseen_count() const { return unseen_count_; }
    /// What the processor needed at most for `share` of all frames.
    [[nodiscard]] double cpu_seconds(double share) const { return percentile(cpu_, share); }
    /// What the graphics chip needed at most for `share` of all frames.
    [[nodiscard]] double gpu_seconds(double share) const { return percentile(gpu_, share); }
    /// The chip may run slower when it has little to do, so this says more than gpu_seconds().
    [[nodiscard]] double spare_seconds(double share) const { return percentile(spare_, share); }

    [[nodiscard]] std::string summary() const;

    /// The value that `share` of all values do not exceed. 0 without values.
    [[nodiscard]] static double percentile(std::vector<double> values, double share);

private:
    [[nodiscard]] double usual_gap() const { return percentile(gaps_, 0.5); }

    std::vector<double> cpu_;
    std::vector<double> gpu_;
    std::vector<double> spare_;
    std::vector<double> gaps_;
    std::size_t unseen_count_ = 0;
    double last_shown_at_ = 0.0;
    bool is_paused_ = true;
};

}  // namespace vw::client
