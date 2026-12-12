#pragma once

#include <cmath>
#include <functional>
#include <numbers>
#include <random>
#include <vector>

namespace vw::client {

/// Heights over time, as a headset would report them.
class BodyMoves {
public:
    static constexpr double kFrameSeconds = 1.0 / 90.0;

    explicit BodyMoves(float start) : height_(start) {}

    BodyMoves& hold(float seconds) {
        return add(seconds, [height = height_](float) { return height; });
    }

    /// The way people move a body part from one place to another: they speed up and
    /// slow down evenly.
    BodyMoves& move_to(float height, float seconds) {
        return add(seconds, [from = height_, height](float share) {
            return from + (height - from) * share * share * share *
                              (10.0F + share * (-15.0F + share * 6.0F));
        });
    }

    BodyMoves& sway(float metres, float per_second, float seconds) {
        return add(seconds, [=, height = height_](float share) {
            return height + metres * std::sin(2 * std::numbers::pi_v<float> * per_second * share * seconds);
        });
    }

    /// Pushes off from where they are, goes up by `metres` more and lands there again.
    BodyMoves& fly(float metres) {
        constexpr float kGravity = 9.81F;
        const auto seconds = 2 * std::sqrt(2 * metres / kGravity);
        return add(seconds, [=, height = height_](float share) {
            return height + 4 * metres * share * (1 - share);
        });
    }

    /// A hop of a standing person: bend, push off over the toes, fly, land and stand.
    BodyMoves& hop(float metres, float bend = 0.15F) {
        const auto standing = height_;
        move_to(standing - bend, 0.3F);
        // They leave the floor at full speed.
        const auto toes = standing + 0.06F;
        const auto from = height_;
        const auto speed = std::sqrt(2 * 9.81F * metres);
        const auto seconds = 2 * (toes - from) / speed;
        add(seconds, [=](float share) { return from + (toes - from) * share * share; });
        height_ = toes;
        fly(metres);
        return move_to(standing - 0.10F, 0.12F).move_to(standing, 0.3F);
    }

    [[nodiscard]] const std::vector<float>& heights() const { return heights_; }

    /// With the trembling of a tracker.
    [[nodiscard]] std::vector<float> measured(unsigned seed = 1) const {
        auto result = heights_;
        std::mt19937 random{seed};
        std::normal_distribution<float> noise{0.0F, 0.0007F};
        for (auto& height : result) {
            height += noise(random);
        }
        return result;
    }

private:
    BodyMoves& add(float seconds, const std::function<float(float)>& height_at) {
        const auto frames = static_cast<int>(std::lround(seconds / kFrameSeconds));
        for (int frame = 1; frame <= frames; ++frame) {
            height_ = height_at(static_cast<float>(frame) / static_cast<float>(frames));
            heights_.push_back(height_);
        }
        return *this;
    }

    float height_;
    std::vector<float> heights_;
};

}  // namespace vw::client
