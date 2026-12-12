#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace vw::client {

/// A value that glides to where it should be, speeding up and slowing down softly.
/// It takes the same way at any frame rate.
template <std::size_t kParts>
class Glide {
public:
    using Value = std::array<float, kParts>;

    /// Arrives after about five times `seconds`.
    explicit Glide(float seconds) : per_second_(1.0F / seconds) {}

    void put(const Value& value) {
        value_ = value;
        speed_ = {};
    }

    void move_to(const Value& target, float seconds) {
        const auto left = std::exp(-per_second_ * seconds);
        for (std::size_t i = 0; i < kParts; ++i) {
            const auto gap = value_[i] - target[i];
            const auto push = speed_[i] + per_second_ * gap;
            value_[i] = target[i] + (gap + push * seconds) * left;
            speed_[i] = (speed_[i] - per_second_ * push * seconds) * left;
        }
    }

    [[nodiscard]] const Value& value() const { return value_; }

    [[nodiscard]] float distance_to(const Value& other) const {
        auto sum = 0.0F;
        for (std::size_t i = 0; i < kParts; ++i) {
            sum += (value_[i] - other[i]) * (value_[i] - other[i]);
        }
        return std::sqrt(sum);
    }

    [[nodiscard]] float speed() const {
        auto sum = 0.0F;
        for (const auto part : speed_) {
            sum += part * part;
        }
        return std::sqrt(sum);
    }

private:
    float per_second_;
    Value value_{};
    Value speed_{};
};

}  // namespace vw::client
