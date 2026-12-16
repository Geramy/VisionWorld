#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderPlaces.h>

#import <Metal/Metal.h>
#include <simd/simd.h>

#include <cmath>

namespace vw::client {

/// Owns the 2048x2048 directional `Depth32Float` shadow map for real 3D object-on-object and
/// object-on-ground shadows in the Metal backend.
class ShadowMapPass {
public:
    static constexpr std::uint32_t kSize = 2048U;
    static constexpr float kHalfExtent = 72.0F;
    static constexpr float kHalfDepth = 120.0F;

    ShadowMapPass(const PipelineFactory& factory, id<MTLDevice> device)
        : device_(device),
          thing_pipeline_(factory.make_shadow_pipeline(@"thing_shadow_depth_vertex")),
          packed_pipeline_(factory.make_shadow_pipeline(@"packed_shadow_depth_vertex")),
          depth_(factory.make_shadow_depth_state()),
          texture_(make_texture(device, 1U)) {}

    /// Texel-snapped orthographic light-space clip matrix mapping world positions to Metal NDC
    /// `[-1, 1] x [-1, 1] x [0, 1]` centered on `center`.
    [[nodiscard]] static simd_float4x4 light_matrix(simd_float3 center, simd_float3 sun_dir) {
        const simd_float3 fwd = -simd_normalize(sun_dir);
        const simd_float3 up_ref = std::fabs(fwd.y) > 0.98F ? simd_float3{0, 0, 1} : simd_float3{0, 1, 0};
        const simd_float3 right = simd_normalize(simd_cross(up_ref, fwd));
        const simd_float3 up = simd_cross(fwd, right);

        const float texel = (2.0F * kHalfExtent) / static_cast<float>(kSize);
        const float cx = std::floor(simd_dot(right, center) / texel) * texel;
        const float cy = std::floor(simd_dot(up, center) / texel) * texel;
        const float cz = simd_dot(fwd, center);

        const float sx = 1.0F / kHalfExtent;
        const float sy = 1.0F / kHalfExtent;
        const float sz = 1.0F / (2.0F * kHalfDepth);
        const simd_float4 col0{right.x * sx, up.x * sy, fwd.x * sz, 0.0F};
        const simd_float4 col1{right.y * sx, up.y * sy, fwd.y * sz, 0.0F};
        const simd_float4 col2{right.z * sx, up.z * sy, fwd.z * sz, 0.0F};
        const simd_float4 col3{-cx * sx, -cy * sy, (kHalfDepth - cz) * sz, 1.0F};
        return simd_matrix(col0, col1, col2, col3);
    }

    [[nodiscard]] id<MTLRenderCommandEncoder> begin(id<MTLCommandBuffer> commands) {
        if (texture_.width != kSize) {
            texture_ = make_texture(device_, kSize);
        }
        MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor new];
        pass.depthAttachment.texture = texture_;
        pass.depthAttachment.loadAction = MTLLoadActionClear;
        pass.depthAttachment.storeAction = MTLStoreActionStore;
        pass.depthAttachment.clearDepth = 1.0;
        id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
        [encoder setViewport:{0.0, 0.0, static_cast<double>(kSize), static_cast<double>(kSize), 0.0, 1.0}];
        [encoder setDepthStencilState:depth_];
        [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
        [encoder setDepthBias:1.5F slopeScale:2.0F clamp:0.01F];
        return encoder;
    }

    void bind(id<MTLRenderCommandEncoder> encoder) const {
        [encoder setFragmentTexture:texture_ atIndex:VWTextureIndexShadowMap];
    }

    [[nodiscard]] id<MTLRenderPipelineState> thing_pipeline() const { return thing_pipeline_; }
    [[nodiscard]] id<MTLRenderPipelineState> packed_pipeline() const { return packed_pipeline_; }

private:
    [[nodiscard]] static id<MTLTexture> make_texture(id<MTLDevice> device, std::uint32_t side) {
        MTLTextureDescriptor* desc =
            [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float
                                                               width:side
                                                              height:side
                                                           mipmapped:NO];
        desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        desc.storageMode = MTLStorageModePrivate;
        return [device newTextureWithDescriptor:desc];
    }

    id<MTLDevice> device_;
    id<MTLRenderPipelineState> thing_pipeline_;
    id<MTLRenderPipelineState> packed_pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLTexture> texture_;
};

}  // namespace vw::client
