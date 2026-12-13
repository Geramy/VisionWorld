#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <span>

namespace vw::voice {

/// Brings sound to another sample rate as it comes in. It draws straight lines between the
/// samples, which is enough for speech, and does nothing at all when both rates are equal.
class RateChanger {
public:
    RateChanger(double from_hz, double to_hz) : stride_(from_hz / to_hz) {}

    /// Calls `take(sound)` for the result, in pieces. Takes no memory.
    template <std::invocable<std::span<const float>> Take>
    void change(std::span<const float> sound, Take&& take) {
        if (stride_ == 1.0) {
            take(sound);
            return;
        }
        for (const auto sample : sound) {
            for (; position_ < 1.0; position_ += stride_) {
                piece_[filled_++] = last_ + static_cast<float>(position_) * (sample - last_);
                if (filled_ == piece_.size()) {
                    flush(take);
                }
            }
            position_ -= 1.0;
            last_ = sample;
        }
        flush(take);
    }

private:
    template <typename Take>
    void flush(Take& take) {
        if (filled_ > 0) {
            take(std::span<const float>{piece_}.first(filled_));
            filled_ = 0;
        }
    }

    double stride_;
    /// Of the next result, between the last sample and the one to come.
    double position_ = 0.0;
    float last_ = 0.0F;
    std::array<float, 512> piece_{};
    std::size_t filled_ = 0;
};

}  // namespace vw::voice
