#pragma once

#include <VWPhysics/Core/Real3.hpp>

#include <cstddef>
#include <cstdint>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#else
#include <emmintrin.h>
#endif

namespace vw::physics {

/// Four numbers at once. Every processor does with them exactly what it does with four
/// single ones, so nothing depends on which things share one.
inline constexpr std::size_t kLanes = 4;
#ifdef _MSC_VER
struct alignas(16) LaneMask {
    std::int32_t v[kLanes]{};
    [[nodiscard]] std::int32_t& operator[](std::size_t i) { return v[i]; }
    [[nodiscard]] std::int32_t operator[](std::size_t i) const { return v[i]; }
    [[nodiscard]] friend LaneMask operator&(LaneMask a, LaneMask b) {
        return {{a.v[0] & b.v[0], a.v[1] & b.v[1], a.v[2] & b.v[2], a.v[3] & b.v[3]}};
    }
    [[nodiscard]] friend LaneMask operator|(LaneMask a, LaneMask b) {
        return {{a.v[0] | b.v[0], a.v[1] | b.v[1], a.v[2] | b.v[2], a.v[3] | b.v[3]}};
    }
    [[nodiscard]] friend LaneMask operator~(LaneMask a) {
        return {{~a.v[0], ~a.v[1], ~a.v[2], ~a.v[3]}};
    }
};
struct alignas(16) Lanes {
    float v[kLanes]{};
    [[nodiscard]] float& operator[](std::size_t i) { return v[i]; }
    [[nodiscard]] float operator[](std::size_t i) const { return v[i]; }
    [[nodiscard]] friend Lanes operator-(Lanes a) { return {{-a.v[0], -a.v[1], -a.v[2], -a.v[3]}}; }
    [[nodiscard]] friend Lanes operator+(Lanes a, Lanes b) {
        return {{a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3]}};
    }
    [[nodiscard]] friend Lanes operator-(Lanes a, Lanes b) {
        return {{a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2], a.v[3] - b.v[3]}};
    }
    [[nodiscard]] friend Lanes operator*(Lanes a, Lanes b) {
        return {{a.v[0] * b.v[0], a.v[1] * b.v[1], a.v[2] * b.v[2], a.v[3] * b.v[3]}};
    }
    [[nodiscard]] friend Lanes operator*(Lanes a, float s) {
        return {{a.v[0] * s, a.v[1] * s, a.v[2] * s, a.v[3] * s}};
    }
    [[nodiscard]] friend Lanes operator*(float s, Lanes a) { return a * s; }
    [[nodiscard]] friend Lanes operator/(Lanes a, Lanes b) {
        return {{a.v[0] / b.v[0], a.v[1] / b.v[1], a.v[2] / b.v[2], a.v[3] / b.v[3]}};
    }
    [[nodiscard]] friend LaneMask operator>(Lanes a, Lanes b) {
        return {{a.v[0] > b.v[0] ? -1 : 0, a.v[1] > b.v[1] ? -1 : 0, a.v[2] > b.v[2] ? -1 : 0,
                 a.v[3] > b.v[3] ? -1 : 0}};
    }
    [[nodiscard]] friend LaneMask operator<(Lanes a, Lanes b) {
        return {{a.v[0] < b.v[0] ? -1 : 0, a.v[1] < b.v[1] ? -1 : 0, a.v[2] < b.v[2] ? -1 : 0,
                 a.v[3] < b.v[3] ? -1 : 0}};
    }
};
[[nodiscard]] inline Lanes all(float value) { return {{value, value, value, value}}; }
[[nodiscard]] inline Lanes pick(LaneMask mask, Lanes yes, Lanes no) {
    return {{mask.v[0] ? yes.v[0] : no.v[0], mask.v[1] ? yes.v[1] : no.v[1],
             mask.v[2] ? yes.v[2] : no.v[2], mask.v[3] ? yes.v[3] : no.v[3]}};
}
[[nodiscard]] inline Lanes larger(Lanes a, Lanes b) { return pick(a > b, a, b); }
[[nodiscard]] inline Lanes smaller(Lanes a, Lanes b) { return pick(a < b, a, b); }
[[nodiscard]] inline Lanes square_root(Lanes a) {
    Lanes out;
    _mm_store_ps(out.v, _mm_sqrt_ps(_mm_load_ps(a.v)));
    return out;
}
#else
using Lanes = float __attribute__((vector_size(16)));
using LaneMask = std::int32_t __attribute__((vector_size(16)));

[[nodiscard]] inline Lanes all(float value) { return Lanes{value, value, value, value}; }

[[nodiscard]] inline Lanes pick(LaneMask mask, Lanes yes, Lanes no) {
    return reinterpret_cast<Lanes>((mask & reinterpret_cast<LaneMask>(yes)) |
                                   (~mask & reinterpret_cast<LaneMask>(no)));
}
[[nodiscard]] inline Lanes larger(Lanes a, Lanes b) { return pick(a > b, a, b); }
[[nodiscard]] inline Lanes smaller(Lanes a, Lanes b) { return pick(a < b, a, b); }
[[nodiscard]] inline Lanes square_root(Lanes a) {
#if defined(__ARM_NEON)
    return reinterpret_cast<Lanes>(vsqrtq_f32(reinterpret_cast<float32x4_t>(a)));
#else
    return reinterpret_cast<Lanes>(_mm_sqrt_ps(reinterpret_cast<__m128>(a)));
#endif
}
#endif

/// Four Real3 at once.
struct Lanes3 {
    Lanes x{};
    Lanes y{};
    Lanes z{};

    void set(std::size_t lane, const Real3& v) {
        x[lane] = v.x;
        y[lane] = v.y;
        z[lane] = v.z;
    }

    [[nodiscard]] friend Lanes3 operator+(const Lanes3& a, const Lanes3& b) {
        return {a.x + b.x, a.y + b.y, a.z + b.z};
    }
    [[nodiscard]] friend Lanes3 operator-(const Lanes3& a, const Lanes3& b) {
        return {a.x - b.x, a.y - b.y, a.z - b.z};
    }
    [[nodiscard]] friend Lanes3 operator*(const Lanes3& a, Lanes factor) {
        return {a.x * factor, a.y * factor, a.z * factor};
    }
    [[nodiscard]] Lanes dot(const Lanes3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
};

}  // namespace vw::physics
