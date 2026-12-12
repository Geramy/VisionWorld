#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

namespace vw::bot {

/// Runs round and round. The path is easy to predict, so errors are easy to see.
class CircleBehaviour : public IBotBehaviour<CircleBehaviour> {
public:
    static constexpr bool kBreaksRules = false;
    static constexpr float kSpeedMetresPerSecond = 4.0F;
    /// Small circles are run more slowly, as by people.
    static constexpr float kMetresPerSecondSquared = 3.0F;

    explicit CircleBehaviour(float radius_metres) : radius_(radius_metres) {}

private:
    friend class IBotBehaviour<CircleBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds);

    float radius_;
    float angle_ = 0.0F;
};

}  // namespace vw::bot
