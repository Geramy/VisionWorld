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
