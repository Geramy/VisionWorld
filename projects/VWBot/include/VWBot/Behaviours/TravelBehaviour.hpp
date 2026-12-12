#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

#include <cmath>
#include <cstdint>

namespace vw::bot {

/// Flies straight on for ever, each bot its own way, so that a crowd spreads out.
class TravelBehaviour : public IBotBehaviour<TravelBehaviour> {
public:
    static constexpr bool kBreaksRules = false;
    static constexpr float kSpeedMetresPerSecond = 20.0F;

    explicit TravelBehaviour(std::uint32_t number)
        : heading_(kGoldenAngle * static_cast<float>(number)) {}

private:
    friend class IBotBehaviour<TravelBehaviour>;

    /// Turning by this much each time spreads any number of headings evenly.
    static constexpr float kGoldenAngle = 2.3999632F;

    [[nodiscard]] wire::Vec3 do_step(float seconds) {
        const auto distance = kSpeedMetresPerSecond * seconds;
        return {distance * std::cos(heading_), 0.0F, distance * std::sin(heading_)};
    }

    float heading_;
};

}  // namespace vw::bot
