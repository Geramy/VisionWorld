#pragma once

#include <VWClientCore/Movement/LevelStep.hpp>

#include <cmath>
#include <optional>

namespace vw::client {

/// How somebody moves across the map, in metres per second. It always changes gradually.
class Momentum {
public:
    static constexpr float kSpeedUpPerSecond = 4.0F;
    static constexpr float kSlowDownPerSecond = 5.0F;

    /// Turns the way they go, about the upright axis.
    void turn(float angle);
    /// What somebody asks for who faces `yaw`.
    struct Wish {
        float right = 0.0F;
        float forward = 0.0F;
        float metres_per_second = 0.0F;
        float yaw = 0.0F;
    };
    /// For one frame. Bigger people change their speed faster.
    void change(const Wish& wish, float scale, float seconds);
    /// As fast as they really went.
    void went(const LevelStep& step, float seconds) {
        speed_ = {step.x / seconds, step.z / seconds};
    }

    [[nodiscard]] LevelStep in(float seconds) const {
        return {speed_.x * seconds, speed_.z * seconds};
    }
    [[nodiscard]] float metres_per_second() const { return std::hypot(speed_.x, speed_.z); }
    /// As in PlayerStance. Empty for those who go slower than `slowest`.
    [[nodiscard]] std::optional<float> way(float slowest) const {
        return metres_per_second() > slowest ? std::optional{std::atan2(-speed_.x, -speed_.z)}
                                             : std::nullopt;
    }

private:
    LevelStep speed_;
};

}  // namespace vw::client
