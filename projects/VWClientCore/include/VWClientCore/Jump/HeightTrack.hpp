#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace vw::client {

/// How high a head or a hand was in the last moments, and what that says about its
/// movement. Heights are in metres and times in seconds.
class HeightTrack {
public:
    /// Starts again after a gap in time, or a leap that no body can make.
    void add(double seconds, float height);

    /// False until it has watched for long enough to tell how things move.
    [[nodiscard]] bool is_ready() const;
    /// Metres per second upwards, just now.
    [[nodiscard]] float speed() const { return speed_before(0.0F); }
    /// How the speed changes, in metres per second squared. Falling freely is -9.8.
    [[nodiscard]] float acceleration() const;
    /// How far up it went in the last `seconds`.
    [[nodiscard]] float rise_in(float seconds) const;

private:
    struct Sample {
        double seconds = 0.0;
        float height = 0.0F;
    };

    /// Over this long the speed is measured. Shorter only shows the noise.
    static constexpr float kSpeedSeconds = 0.05F;
    static constexpr std::size_t kSamples = 64;

    /// `age` 0 is the newest.
    [[nodiscard]] const Sample& sample(std::size_t age) const {
        return samples_[(count_ - 1 - age) % kSamples];
    }
    [[nodiscard]] std::size_t kept() const { return std::min(count_, kSamples); }
    [[nodiscard]] float height_before(float seconds_ago) const;
    [[nodiscard]] float speed_before(float seconds_ago) const;

    std::array<Sample, kSamples> samples_;
    std::size_t count_ = 0;
};

}  // namespace vw::client
