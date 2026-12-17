#pragma once

#include <VWPhysics/Core/Lanes.hpp>
#include <VWPhysics/Solver/BodyMotion.hpp>

#include <array>
#include <cstdint>
#include <cstring>

namespace vw::physics {

/// The speeds, or the ways gone, of four things.
struct LaneMotion {
    Lanes3 straight;
    Lanes3 round;

    using Places = std::array<std::uint32_t, kLanes>;

    [[nodiscard]] static LaneMotion speeds(const BodyMotion* motions, const Places& places) {
        return {four(motions, places, 0), four(motions, places, 4)};
    }
    [[nodiscard]] static LaneMotion ways(const BodyMotion* motions, const Places& places) {
        return {four(motions, places, 8), four(motions, places, 12)};
    }

    /// Puts the speeds back for the lanes with a bit in `who`.
    void put_speeds(BodyMotion* motions, const Places& places, std::uint32_t who) const {
        put(straight, motions, places, who, 0);
        put(round, motions, places, who, 4);
    }

private:
    [[nodiscard]] static Lanes row(const BodyMotion* motions, std::uint32_t place,
                                   std::size_t first) {
        Lanes lanes;
        std::memcpy(&lanes, reinterpret_cast<const float*>(motions + place) + first, sizeof lanes);
        return lanes;
    }

    [[nodiscard]] static Lanes3 four(const BodyMotion* motions, const Places& places,
                                     std::size_t first) {
        const auto a = row(motions, places[0], first);
        const auto b = row(motions, places[1], first);
        const auto c = row(motions, places[2], first);
        const auto d = row(motions, places[3], first);
#ifdef _MSC_VER
        return {{{a[0], b[0], c[0], d[0]}},
                {{a[1], b[1], c[1], d[1]}},
                {{a[2], b[2], c[2], d[2]}}};
#else
        const auto ab_low = __builtin_shufflevector(a, b, 0, 4, 1, 5);
        const auto cd_low = __builtin_shufflevector(c, d, 0, 4, 1, 5);
        const auto ab_high = __builtin_shufflevector(a, b, 2, 6, 3, 7);
        const auto cd_high = __builtin_shufflevector(c, d, 2, 6, 3, 7);
        return {__builtin_shufflevector(ab_low, cd_low, 0, 1, 4, 5),
                __builtin_shufflevector(ab_low, cd_low, 2, 3, 6, 7),
                __builtin_shufflevector(ab_high, cd_high, 0, 1, 4, 5)};
#endif
    }

    static void put(const Lanes3& v, BodyMotion* motions, const Places& places, std::uint32_t who,
                    std::size_t first) {
#ifdef _MSC_VER
        const std::array<Lanes, kLanes> rows{{
            {{v.x[0], v.y[0], v.z[0], 0.0F}},
            {{v.x[1], v.y[1], v.z[1], 0.0F}},
            {{v.x[2], v.y[2], v.z[2], 0.0F}},
            {{v.x[3], v.y[3], v.z[3], 0.0F}},
        }};
#else
        const Lanes none{};
        const auto xy_low = __builtin_shufflevector(v.x, v.y, 0, 4, 1, 5);
        const auto xy_high = __builtin_shufflevector(v.x, v.y, 2, 6, 3, 7);
        const auto z_low = __builtin_shufflevector(v.z, none, 0, 4, 1, 5);
        const auto z_high = __builtin_shufflevector(v.z, none, 2, 6, 3, 7);
        const std::array<Lanes, kLanes> rows{__builtin_shufflevector(xy_low, z_low, 0, 1, 4, 5),
                                             __builtin_shufflevector(xy_low, z_low, 2, 3, 6, 7),
                                             __builtin_shufflevector(xy_high, z_high, 0, 1, 4, 5),
                                             __builtin_shufflevector(xy_high, z_high, 2, 3, 6, 7)};
#endif
        for (std::size_t lane = 0; lane < kLanes; ++lane) {
            if ((who >> lane & 1U) != 0) {
                std::memcpy(reinterpret_cast<float*>(motions + places[lane]) + first, &rows[lane],
                            sizeof(Lanes));
            }
        }
    }
};

}  // namespace vw::physics
