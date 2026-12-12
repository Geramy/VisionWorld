#include <VWClient/Avatar/FigureShape.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWShared/Avatar/Skeleton.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// A limb that is round at both ends and changes evenly in thickness.
struct Limb {
    simd_float3 from;
    simd_float3 to;
    float from_radius;
    float to_radius;
};

/// The left half. The right half mirrors it.
constexpr Limb kThigh{{0.088F, 0.90F, 0.0F}, {0.096F, 0.49F, -0.006F}, 0.086F, 0.062F};
constexpr Limb kShin{{0.096F, 0.49F, -0.006F}, {0.100F, 0.10F, 0.012F}, 0.062F, 0.046F};
constexpr Limb kFoot{{0.100F, 0.048F, 0.030F}, {0.112F, 0.042F, -0.120F}, 0.050F, 0.046F};
constexpr Limb kUpperArm{{0.195F, 1.385F, 0.0F}, {0.262F, 1.110F, 0.010F}, 0.058F, 0.045F};
constexpr Limb kForearm{{0.262F, 1.110F, 0.010F}, {0.282F, 0.865F, -0.030F}, 0.045F, 0.034F};
constexpr Limb kHand{{0.283F, 0.835F, -0.036F}, {0.281F, 0.775F, -0.046F}, 0.040F, 0.034F};

/// Drawn flatter than they are wide.
constexpr Limb kBelly{{0.0F, 0.97F, 0.0F}, {0.0F, 1.16F, 0.0F}, 0.150F, 0.138F};
constexpr Limb kChest{{0.0F, 1.16F, 0.0F}, {0.0F, 1.34F, 0.0F}, 0.138F, 0.172F};
constexpr float kTorsoFlatness = 0.70F;

constexpr Limb kNeck{{0.0F, 1.40F, 0.005F}, {0.0F, 1.55F, -0.005F}, 0.052F, 0.048F};
// Shaders cannot read the skeleton.
static_assert(VW_FIGURE_EYE_HEIGHT == avatar::Skeleton::kEyeHeightMetres);
constexpr simd_float3 kHeadCentre{0.0F, VW_FIGURE_EYE_HEIGHT - 0.005F, -0.008F};
constexpr simd_float3 kHeadRadii{0.114F, 0.138F, 0.122F};

float distance_to_limb(simd_float3 point, const Limb& limb) {
    const auto axis = limb.to - limb.from;
    const auto along =
        std::clamp(simd_dot(point - limb.from, axis) / simd_length_squared(axis), 0.0F, 1.0F);
    return simd_distance(point, limb.from + axis * along) -
           std::lerp(limb.from_radius, limb.to_radius, along);
}

float distance_to_torso(simd_float3 point, const Limb& limb) {
    point.z /= kTorsoFlatness;
    return distance_to_limb(point, limb) * kTorsoFlatness;
}

float distance_to_head(simd_float3 point) {
    const auto scaled = (point - kHeadCentre) / kHeadRadii;
    return (simd_length(scaled) - 1.0F) * simd_reduce_min(kHeadRadii);
}

/// Joins two shapes with a soft crease `blend` metres wide.
float join(float a, float b, float blend) {
    const auto overlap = std::max(blend - std::abs(a - b), 0.0F) / blend;
    return std::min(a, b) - overlap * overlap * blend * 0.25F;
}

float distance_to_leg(simd_float3 point) {
    const auto leg =
        join(distance_to_limb(point, kThigh), distance_to_limb(point, kShin), 0.04F);
    return join(leg, distance_to_limb(point, kFoot), 0.05F);
}

float distance_to_arm(simd_float3 point) {
    const auto arm =
        join(distance_to_limb(point, kUpperArm), distance_to_limb(point, kForearm), 0.03F);
    return join(arm, distance_to_limb(point, kHand), 0.02F);
}

simd_float3 mirrored(simd_float3 point) {
    point.x = std::abs(point.x);
    return point;
}

}  // namespace

float FigureShape::distance_to(simd_float3 point) {
    const auto side = mirrored(point);
    auto distance = join(distance_to_torso(side, kBelly), distance_to_torso(side, kChest), 0.06F);
    distance = join(distance, distance_to_leg(side), 0.05F);
    distance = join(distance, distance_to_limb(side, kNeck), 0.04F);
    distance = join(distance, distance_to_head(side), 0.025F);
    // A wide crease would web the arms to the body, so it narrows below the armpit.
    const auto crease = std::lerp(0.012F, 0.07F, simd_smoothstep(1.20F, 1.36F, point.y));
    return join(distance, distance_to_arm(side), crease);
}

float FigureShape::leg_at(simd_float3 point) {
    const auto side = mirrored(point);
    // Fades out over the hips, and towards the middle where the legs meet.
    const auto apart = std::lerp(1.0F, simd_smoothstep(-0.01F, 0.05F, side.x),
                                 simd_smoothstep(0.68F, 0.82F, point.y));
    return (1.0F - arm_at(point)) * (1.0F - simd_smoothstep(0.80F, 0.99F, point.y)) * apart;
}

float FigureShape::arm_at(simd_float3 point) {
    const auto side = mirrored(point);
    const auto body = std::min({distance_to_torso(side, kBelly), distance_to_torso(side, kChest),
                                distance_to_leg(side)});
    const auto closer_to_arm = body - distance_to_arm(side);
    return simd_smoothstep(-0.015F, 0.03F, closer_to_arm) *
           (1.0F - simd_smoothstep(1.34F, 1.45F, point.y));
}

}  // namespace vw::client
