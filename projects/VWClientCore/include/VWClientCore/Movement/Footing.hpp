#pragma once

#include <VWClientCore/Movement/IGround.hpp>

#include <cmath>

namespace vw::client {

/// Keeps a walker out of deep water and off cliffs, whatever the land.
template <typename Ground>
class Footing {
public:
    static constexpr float kMaxWaterMetres = 1.0F;
    /// Metres up for each metre along: 40 degrees.
    static constexpr float kMaxSlope = 0.84F;

    struct Step {
        float x = 0.0F;
        float z = 0.0F;
    };

    explicit Footing(const Ground& ground) : ground_(ground) {}

    /// How much of `step` a walker at (x, z) can take. They slide along a cliff or
    /// the edge of deep water instead of sticking to it.
    [[nodiscard]] Step allowed(float x, float z, const Step& step) const {
        const auto here = ground_.at(x, z);
        const auto there = ground_.at(x + step.x, z + step.z);
        if (is_open(here, there, step)) {
            return step;
        }
        const auto steepness = std::hypot(there.rise_x, there.rise_z);
        if (steepness <= 0.0F) {
            return {};
        }
        const Step along{-there.rise_z / steepness, there.rise_x / steepness};
        const auto length = step.x * along.x + step.z * along.z;
        const Step slide{along.x * length, along.z * length};
        return is_open(here, ground_.at(x + slide.x, z + slide.z), slide) ? slide : Step{};
    }

    /// The height of the feet. The water carries someone who is out of their depth.
    [[nodiscard]] float height_at(float x, float z) const {
        return std::fmax(ground_.at(x, z).height, ground_.sea_level() - kMaxWaterMetres);
    }

private:
    /// Someone who got into a bad place can always leave it.
    [[nodiscard]] bool is_open(const GroundPoint& here, const GroundPoint& there,
                               const Step& step) const {
        constexpr float kLevel = 0.01F;
        const auto climb = there.height - here.height;
        const auto level = kLevel * std::hypot(step.x, step.z);
        const bool is_deep = there.height < ground_.sea_level() - kMaxWaterMetres;
        const bool is_cliff = std::hypot(there.rise_x, there.rise_z) > kMaxSlope;
        return !(is_deep && climb < -level) && !(is_cliff && climb > level);
    }

    const Ground& ground_;
};

}  // namespace vw::client
