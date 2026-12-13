#pragma once

#include <VWBot/Behaviours/CircleBehaviour.hpp>
#include <VWBot/Behaviours/IBotBehaviour.hpp>

#include <cmath>
#include <numbers>

namespace vw::bot {

/// Goes in a circle, and where that is in deep water, dives and comes up again.
class DiveBehaviour : public IBotBehaviour<DiveBehaviour> {
public:
    static constexpr bool kBreaksRules = false;
    static constexpr float kDeepestMetres = 4.0F;
    static constexpr float kSecondsForOneDive = 16.0F;

    explicit DiveBehaviour(float radius_metres) : swim_(radius_metres) {}

private:
    friend class IBotBehaviour<DiveBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds) {
        seconds_ = std::fmod(seconds_ + seconds, kSecondsForOneDive);
        return swim_.step(seconds);
    }

    [[nodiscard]] float do_height() const {
        const auto round = 2.0F * std::numbers::pi_v<float> * seconds_ / kSecondsForOneDive;
        return -0.5F * kDeepestMetres * (1.0F - std::cos(round));
    }

    CircleBehaviour swim_;
    float seconds_ = 0.0F;
};

}  // namespace vw::bot
