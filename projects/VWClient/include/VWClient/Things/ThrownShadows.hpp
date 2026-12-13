#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWShared/Things/Shape.hpp>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>

namespace vw::client {

/// Where the shadows of things fall. Things seldom move, so it is worked out once for each, and
/// again when the ground or the sun has changed.
class ThrownShadows {
public:
    /// Call it once a frame, before `find`. `sun` is the way to it.
    void follow(const WorldGround& ground, simd_float3 sun);

    /// With no strength yet. Null where no ground is known. Valid until the next call.
    [[nodiscard]] const VWThingShadow* find(const VWThing& thing, things::Shape shape,
                                            const WorldGround& ground);

private:
    struct PlaceHash {
        std::size_t operator()(const simd_float3& place) const;
    };
    struct IsSamePlace {
        bool operator()(const simd_float3& a, const simd_float3& b) const { return simd_equal(a, b); }
    };

    /// False where no ground is known.
    bool work_out(VWThingShadow& shadow, const WorldGround& ground) const;

    simd_float3 sun_{};
    /// Which land it is: its visit and the land itself.
    std::pair<std::uint32_t, const DrawnLand*> land_{};
    /// By the middle of the thing.
    std::unordered_map<simd_float3, VWThingShadow, PlaceHash, IsSamePlace> shadows_;
};

}  // namespace vw::client
