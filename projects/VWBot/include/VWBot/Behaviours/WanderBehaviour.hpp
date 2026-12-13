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

    /// With `nearest_metres` it walks around the start of the world, and keeps away from it. It
    /// leaves the start to the west, as the Showcase stands in the east.
    explicit WanderBehaviour(std::uint32_t seed, float nearest_metres = 0.0F)
        : random_(seed), nearest_metres_(nearest_metres) {}

private:
    friend class IBotBehaviour<WanderBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds);
    void do_is_at(const wire::Vec3& from_middle) { here_ = from_middle; }
    [[nodiscard]] bool do_is_around_start() const { return nearest_metres_ > 0.0F; }
    void choose_direction();

    std::mt19937 random_;
    float heading_ = 0.0F;
    float seconds_left_ = 0.0F;
    float nearest_metres_;
    wire::Vec3 here_{};
};

}  // namespace vw::bot
