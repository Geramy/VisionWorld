#pragma once

#include <VWClientCore/Land/LandMesh.hpp>

#include <span>

namespace vw::client {

/// Where land can show bare rock: where it is steep or high. Most land can not, and is cheaper to
/// draw. GroundMix.h decides for each place, with the same numbers.
class BareRock {
public:
    /// Rock begins from this height above the sea.
    static constexpr float kFromMetres = 92.0F;
    /// Land on edge counts as so much higher than level land.
    static constexpr float kSteepMetres = 150.0F;
    /// And wherever the ground faces up by less than this; 1 is level.
    static constexpr float kUpright = 0.80F;
    /// The noise of the ground raises a place by so much at most.
    static constexpr float kNoiseMetres = 2.5F;

    /// Whether any place between these points may have some. Says yes rather once too often.
    [[nodiscard]] static bool may_show(std::span<const LandVertex> points, float sea_height);
};

}  // namespace vw::client
