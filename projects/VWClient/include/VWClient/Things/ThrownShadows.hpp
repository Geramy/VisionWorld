#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClientCore/Scene/ThingBlock.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#include <simd/simd.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <utility>

namespace vw::client {

/// Where the shadows of things fall, as the graphics chip reads them. Things seldom move, so it
/// is worked out once for each block of them, and again when the ground or the sun has changed.
/// Each frame does only some blocks. One whose things have changed comes first; where many come
/// at once, as with a new square of a town, their shadows take some frames.
class ThrownShadows {
public:
    struct Shadows {
        std::span<const VWThingShadow> shadows;
        /// How far from the things of the block they reach.
        float beyond;
    };

    /// Call it once a frame, before `of`. `sun` is the way to it, and `blocks` is how many the
    /// list has that the things come from.
    void follow(const WorldGround& ground, simd_float3 sun, std::size_t blocks);

    /// Those of the block with that number. Valid until the next follow().
    [[nodiscard]] Shadows of(std::size_t number, const ThingBlock& block, const ThingScene& things,
                             const WorldGround& ground);

    /// For a block that will soon be near. Does nothing when others had to be worked out already.
    void prepare(std::size_t number, const ThingBlock& block, const ThingScene& things, const WorldGround& ground);

    /// For how many blocks that was not kept, since the last follow().
    [[nodiscard]] std::size_t worked_out() const { return worked_out_; }

private:
    struct Kept {
        std::array<VWThingShadow, ThingBlock::kThings> shadows;
        /// Which thing of the block each of them belongs to.
        ThingBlock::Places places;
        std::size_t count = 0;
        float beyond = 0.0F;
        /// Those of the block. 0 before there was one.
        std::uint32_t filled = 0;
        std::uint32_t owner = 0;
        std::uint32_t stood = 0;
        std::uint32_t light = 0;
    };

    void work_out(Kept& kept, const ThingBlock& block, const ThingScene& things, const WorldGround& ground) const;
    /// The scene begins somewhere else, and the shadows go along with their things.
    static void move(Kept& kept, const ThingBlock& block);
    /// False where no ground is known.
    [[nodiscard]] bool throw_one(VWThingShadow& shadow, const WorldGround& ground) const;

    /// As it was when `light_` became another one.
    simd_float3 sun_{};
    /// Which land it is: its visit and the land itself.
    std::pair<std::uint32_t, const DrawnLand*> land_{};
    /// Another one for each other land or sun.
    std::uint32_t light_ = 1;
    /// Things whose shadows were worked out since the last follow().
    std::size_t changed_ = 0;
    std::size_t renewed_ = 0;
    std::size_t worked_out_ = 0;
    /// By the number of the block. They stay where they are when more are added.
    std::deque<Kept> kept_;
};

}  // namespace vw::client
