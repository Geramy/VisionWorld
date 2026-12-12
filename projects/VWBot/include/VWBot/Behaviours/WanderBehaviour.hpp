#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

#include <cstdint>
#include <random>

namespace vw::bot {

/// Strolls about like someone looking around, and never far from where it began.
/// The same seed always takes the same walk.
class WanderBehaviour : public IBotBehaviour<WanderBehaviour> {
public:
    static constexpr bool kBreaksRules = false;
    static constexpr float kSpeedMetresPerSecond = 1.4F;
    static constexpr float kMaxDistanceMetres = 40.0F;

    explicit WanderBehaviour(std::uint32_t seed) : random_(seed) {}

private:
    friend class IBotBehaviour<WanderBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds);
    void do_went(const wire::Vec3& offset);
    void choose_direction();

    std::mt19937 random_;
    float heading_ = 0.0F;
    float seconds_left_ = 0.0F;
    float from_start_x_ = 0.0F;
    float from_start_z_ = 0.0F;
};

}  // namespace vw::bot
