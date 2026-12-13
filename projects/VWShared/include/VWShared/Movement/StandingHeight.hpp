#pragma once

namespace vw {

/// The water carries those who are out of their depth, this far below its surface.
inline constexpr float kSwimmersDepthMetres = 1.0F;

/// Where the feet of someone are who stands, or swims, above land of height `land` where
/// the surface of the water is at `water`.
[[nodiscard]] constexpr float standing_height(float land, float water) {
    const auto swimming = water - kSwimmersDepthMetres;
    return land > swimming ? land : swimming;
}

}  // namespace vw
