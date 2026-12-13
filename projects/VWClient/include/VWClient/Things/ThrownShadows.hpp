#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClientCore/Scene/NearThing.hpp>

#include <simd/simd.h>

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace vw::client {

/// Where the shadows of things fall. Things seldom move, so it is worked out once for each, and
/// again when the ground or the sun has changed, for some things in each frame.
class ThrownShadows {
public:
    struct Thrown {
        /// From the middle of the thing to where that throws its shadow.
        simd_float3 from_thing;
        simd_float3 ground_normal;
        /// As in VWThingShadow.
        simd_float2 along;
        simd_float2 across;
    };

    /// Call it once a frame, before `find`. `sun` is the way to it, and `slots` is the room in
    /// the list that the things come from.
    void follow(const WorldGround& ground, simd_float3 sun, std::size_t slots);

    /// Null where no ground is known. Valid until the next follow().
    [[nodiscard]] const Thrown* find(const NearThing& thing, const WorldGround& ground);

    /// How far from the things of a block their shadows may be seen; for SceneList::each_near.
    /// No end for a new block, and now and then for each, as what has come near since counts too.
    [[nodiscard]] float beyond(std::size_t block, std::uint32_t filled);
    void note(const NearThing& thing, float metres);

private:
    struct Block {
        std::uint32_t filled = 0;
        std::uint32_t light = 0;
        float furthest = 0.0F;
    };
    struct Kept {
        Thrown thrown;
        /// That of the thing. 0 before there was one.
        std::uint32_t filled = 0;
        std::uint32_t light = 0;
        bool is_known = false;
    };

    [[nodiscard]] Kept work_out(const NearThing& thing, const WorldGround& ground) const;

    simd_float3 sun_{};
    /// Which land it is: its visit and the land itself.
    std::pair<std::uint32_t, const DrawnLand*> land_{};
    /// Another one for each other land or sun.
    std::uint32_t light_ = 1;
    std::size_t renewed_ = 0;
    /// By the slot of the thing.
    std::vector<Kept> kept_;
    std::vector<Block> blocks_;
    std::size_t frame_ = 0;
};

}  // namespace vw::client
