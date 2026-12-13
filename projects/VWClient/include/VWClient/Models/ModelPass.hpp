#pragma once

#include <VWClient/Models/ModelDrawing.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ViewBounds.hpp>

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// Draws models from files.
class ModelPass {
public:
    explicit ModelPass(const PipelineFactory& factory);

    /// One model where it stands.
    struct Placed {
        const ModelDrawing& drawing;
        /// Takes a point of the file to its place in the world.
        simd_float4x4 world_from_file;
        simd_float3 middle;
        /// From the middle to the furthest point.
        float reach;
    };

    /// What nobody can look through.
    void encode(id<MTLRenderCommandEncoder> encoder, const Placed& model, simd_float3 eye,
                const ViewBounds& bounds) const;
    /// The rest, after everything that is behind it.
    void encode_see_through(id<MTLRenderCommandEncoder> encoder, const Placed& model,
                            simd_float3 eye, const ViewBounds& bounds) const;

private:
    void encode(id<MTLRenderCommandEncoder> encoder, const Placed& model, simd_float3 eye,
                const ViewBounds& bounds, bool is_see_through) const;
    [[nodiscard]] static std::size_t level_of(const Placed& model, simd_float3 eye);

    id<MTLRenderPipelineState> solid_;
    id<MTLRenderPipelineState> see_through_;
    id<MTLDepthStencilState> depth_;
    id<MTLDepthStencilState> depth_behind_;
};

}  // namespace vw::client
