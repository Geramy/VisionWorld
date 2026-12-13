#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

/// Small sums that a moving body needs, in the axes of the skeleton: x to the person's
/// left, y up, z forward. Angles are in radians.
namespace vw::client::body {

using avatar::Rotation;
using avatar::Vector3;

inline constexpr float kPi = std::numbers::pi_v<float>;
inline constexpr float kFullTurn = 2.0F * kPi;

constexpr float degrees(float angle) { return angle * kPi / 180.0F; }

constexpr float dot(const Vector3& a, const Vector3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
constexpr Vector3 cross(const Vector3& a, const Vector3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(const Vector3& v) { return std::sqrt(dot(v, v)); }
inline Vector3 unit(const Vector3& v) { return v * (1.0F / std::max(length(v), 1e-9F)); }

constexpr Vector3 mix(const Vector3& a, const Vector3& b, float share) {
    return a + (b - a) * share;
}
constexpr float smooth(float from, float to, float value) {
    const auto t = std::clamp((value - from) / (to - from), 0.0F, 1.0F);
    return t * t * (3.0F - 2.0F * t);
}
/// Between -half a turn and half a turn.
inline float shortest_turn(float from, float to) { return std::remainder(to - from, kFullTurn); }
/// How far something gets in `seconds` that covers most of its way in `time`.
inline float share_of_way(float seconds, float time) { return 1.0F - std::exp(-seconds / time); }

/// Nods forwards and down.
inline Rotation about_x(float angle) {
    return {std::sin(angle / 2), 0.0F, 0.0F, std::cos(angle / 2)};
}
/// Turns to the person's left.
inline Rotation about_y(float angle) {
    return {0.0F, std::sin(angle / 2), 0.0F, std::cos(angle / 2)};
}
/// Lifts the left side.
inline Rotation about_z(float angle) {
    return {0.0F, 0.0F, std::sin(angle / 2), std::cos(angle / 2)};
}

inline Rotation unit(const Rotation& r) {
    const auto factor = 1.0F / std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return {r.x * factor, r.y * factor, r.z * factor, r.w * factor};
}

/// A `share` of the way from one turn to another, the shorter way round.
inline Rotation mix(const Rotation& a, const Rotation& b, float share) {
    const auto same = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0F ? -share : share;
    const auto left = 1.0F - share;
    return unit(Rotation{a.x * left + b.x * same, a.y * left + b.y * same, a.z * left + b.z * same,
                         a.w * left + b.w * same});
}

/// The same on the other side of the body.
constexpr Vector3 mirrored(const Vector3& v) { return {-v.x, v.y, v.z}; }
constexpr Rotation mirrored(const Rotation& r) { return {r.x, -r.y, -r.z, r.w}; }

/// The shortest turn that takes one direction to another.
inline Rotation turn_between(const Vector3& from, const Vector3& to) {
    const auto a = unit(from);
    const auto b = unit(to);
    const auto cosine = dot(a, b);
    if (cosine < -0.9999F) {
        const auto across = unit(cross(a, std::abs(a.x) < 0.7F ? Vector3{1.0F, 0.0F, 0.0F} : Vector3{0.0F, 1.0F, 0.0F}));
        return {across.x, across.y, across.z, 0.0F};
    }
    const auto axis = cross(a, b);
    return unit(Rotation{axis.x, axis.y, axis.z, 1.0F + cosine});
}

/// The turn that takes one pair of directions at a right angle to another.
inline Rotation turn_frame(const Vector3& along, const Vector3& side, const Vector3& new_along,
                           const Vector3& new_side) {
    const auto first = turn_between(along, new_along);
    const auto rolled = first.turn(side);
    const auto axis = unit(new_along);
    const auto sine = dot(cross(rolled, new_side), axis);
    const auto cosine = dot(rolled, new_side);
    // Half of the angle between the two, without working out the angle.
    const auto whole = std::sqrt(sine * sine + cosine * cosine);
    const auto roll = cosine > 0.0F ? Rotation{axis.x * sine, axis.y * sine, axis.z * sine, whole + cosine}
                                    : Rotation{axis.x * (whole - cosine), axis.y * (whole - cosine),
                                               axis.z * (whole - cosine), sine};
    return unit(roll * first);
}

/// Bits that belong to a person and never change. `number` picks one of many.
constexpr std::uint64_t trait_bits(std::uint64_t person, std::uint32_t number) {
    auto bits = (person + 0x9E37'79B9'7F4A'7C15ULL * (number + 1ULL));
    bits = (bits ^ (bits >> 30)) * 0xBF58'476D'1CE4'E5B9ULL;
    bits = (bits ^ (bits >> 27)) * 0x94D0'49BB'1331'11EBULL;
    return bits ^ (bits >> 31);
}
/// The same as a number from 0 to 1.
constexpr float trait(std::uint64_t person, std::uint32_t number) {
    return static_cast<float>(trait_bits(person, number) >> 40) / static_cast<float>(1U << 24U);
}

}  // namespace vw::client::body
