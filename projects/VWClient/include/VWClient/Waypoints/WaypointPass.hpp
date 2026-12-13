#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Waypoints/ShownWaypoint.hpp>

#include <simd/simd.h>

#include <memory>
#include <span>
#include <vector>

namespace vw::client {

/// Draws the signs of waypoints over the world. However far a place is, its sign looks as large.
class WaypointPass {
public:
    WaypointPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// With the uniforms of the scene bound.
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const ShownWaypoint> signs,
                const simd_float4x4& world_from_head);

private:
    struct Loaded {
        std::shared_ptr<const SignPicture> picture;
        id<MTLTexture> texture;
    };

    [[nodiscard]] id<MTLTexture> texture_of(const std::shared_ptr<const SignPicture>& picture);

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> lines_;
    id<MTLRenderPipelineState> signs_;
    id<MTLDepthStencilState> depth_;
    /// Those of the last frame.
    std::vector<Loaded> loaded_;
};

}  // namespace vw::client
