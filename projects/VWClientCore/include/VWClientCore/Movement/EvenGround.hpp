#pragma once

#include <VWClientCore/Movement/Footing.hpp>

#include <cmath>
#include <numbers>
#include <optional>

namespace vw::client {

/// The ground without its small bumps: averaged over the few metres around a place,
/// where what is near counts most.
template <typename Ground>
class EvenGround {
public:
    explicit EvenGround(const Ground& ground) : footing_(ground) {}

    /// Unknown land around (x, z) counts as level with it. Empty when the place itself
    /// is unknown.
    [[nodiscard]] std::optional<float> height_at(float x, float z) const {
        constexpr int kSteps = 4;
        constexpr float kStepMetres = 0.75F;
        const auto here = footing_.height_at(x, z);
        if (!here) {
            return std::nullopt;
        }
        float weights = 0.0F;
        float above = 0.0F;
        for (int east = -kSteps; east <= kSteps; ++east) {
            for (int south = -kSteps; south <= kSteps; ++south) {
                const auto away = std::hypot(static_cast<float>(east), static_cast<float>(south)) /
                                  static_cast<float>(kSteps);
                if (away >= 1.0F) {
                    continue;
                }
                const auto weight = 1.0F + std::cos(std::numbers::pi_v<float> * away);
                const auto there = footing_.height_at(x + static_cast<float>(east) * kStepMetres,
                                                      z + static_cast<float>(south) * kStepMetres);
                weights += weight;
                above += weight * (there.value_or(*here) - *here);
            }
        }
        return *here + above / weights;
    }

private:
    Footing<Ground> footing_;
};

}  // namespace vw::client
