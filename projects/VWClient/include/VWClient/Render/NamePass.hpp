#pragma once

#include <VWClient/Plates/PlatePass.hpp>
#include <VWClient/Render/PlacedAvatar.hpp>

#include <simd/simd.h>

#include <cstddef>
#include <optional>
#include <span>

namespace vw::client {

/// Draws the names of the people nearby above their heads.
class NamePass {
public:
    /// More would cover each other.
    static constexpr std::size_t kMaxNames = 48;

    NamePass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `people` come nearest first.
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedAvatar> people,
                const PlateSight& sight);

    /// Where somebody's name hangs when the eye is at `eye`.
    [[nodiscard]] static PlatePass::Place place_above(const PlacedAvatar& person, simd_float3 eye);

private:
    PlatePass plates_;
};

}  // namespace vw::client
