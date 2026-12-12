#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <numbers>

namespace vw::bot {

/// Walks as people do: it speeds up, slows down and turns little by little.
class Gait {
public:
    static constexpr float kMetresPerSecondSquared = 3.5F;
    static constexpr float kRadiansPerSecond = std::numbers::pi_v<float>;

    /// The step over the next `seconds` that comes as near to the velocity `wanted` as legs
    /// allow.
    [[nodiscard]] wire::Vec3 towards(const wire::Vec3& wanted, float seconds);

    [[nodiscard]] wire::Vec3 velocity() const;

private:
    bool has_heading_ = false;
    float heading_ = 0.0F;
    float speed_ = 0.0F;
};

}  // namespace vw::bot
