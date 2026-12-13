#pragma once

#include <VWClientCore/Movement/IGround.hpp>
#include <VWClientCore/Movement/LevelStep.hpp>
#include <VWShared/Movement/StandingHeight.hpp>

#include <cmath>
#include <optional>

namespace vw::client {

/// Keeps a walker off cliffs and on land that is there, and lets them swim.
template <typename Ground>
class Footing {
public:
    /// Metres up for each metre along: 40 degrees.
    static constexpr float kMaxSlope = 0.84F;

    using Step = LevelStep;

    explicit Footing(const Ground& ground) : ground_(ground) {}

    /// How much of `step` a walker at (x, z) can take. They slide along a cliff
    /// instead of sticking to it.
    [[nodiscard]] Step allowed(float x, float z, const Step& step) const {
        const auto here = ground_.at(x, z);
        const auto there = ground_.at(x + step.x, z + step.z);
        if (is_open(here, there, step, ground_.water_at(x + step.x, z + step.z))) {
            return step;
        }
        const auto steepness = std::hypot(there.rise_x, there.rise_z);
        if (!there.is_known || steepness <= 0.0F) {
            return {};
        }
        const Step along{-there.rise_z / steepness, there.rise_x / steepness};
        const auto length = step.x * along.x + step.z * along.z;
        const Step slide{along.x * length, along.z * length};
        const auto beside = ground_.at(x + slide.x, z + slide.z);
        return is_open(here, beside, slide, ground_.water_at(x + slide.x, z + slide.z)) ? slide
                                                                                       : Step{};
    }

    /// The height of the feet. The water carries someone who is out of their depth.
    /// Empty where the land is unknown.
    [[nodiscard]] std::optional<float> height_at(float x, float z) const {
        const auto ground = ground_.at(x, z);
        if (!ground.is_known) {
            return std::nullopt;
        }
        return standing_height(ground.height, ground_.water_at(x, z));
    }

    /// The bottom where people swim, as they cannot stand. Empty everywhere else.
    [[nodiscard]] std::optional<float> bottom_at(float x, float z) const {
        const auto ground = ground_.at(x, z);
        return ground.is_known && is_deep(ground, ground_.water_at(x, z))
                   ? std::optional{ground.height}
                   : std::nullopt;
    }

private:
    [[nodiscard]] static bool is_deep(const GroundPoint& ground, float water) {
        return ground.height < water - kSwimmersDepthMetres;
    }

    /// `water` is its surface at `there`. Someone who got into a bad place can always leave
    /// it.
    [[nodiscard]] bool is_open(const GroundPoint& here, const GroundPoint& there,
                               const Step& step, float water) const {
        if (!here.is_known || !there.is_known) {
            return there.is_known;
        }
        constexpr float kLevel = 0.01F;
        const auto climb = there.height - here.height;
        const auto level = kLevel * std::hypot(step.x, step.z);
        const bool is_cliff = std::hypot(there.rise_x, there.rise_z) > kMaxSlope;
        return !is_cliff || climb <= level || is_deep(there, water);
    }

    const Ground& ground_;
};

}  // namespace vw::client
