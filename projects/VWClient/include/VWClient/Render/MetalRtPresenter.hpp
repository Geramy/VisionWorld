#pragma once

#include <VWClient/Render/EyePicture.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/WorldMoment.hpp>

#import <Metal/Metal.h>
#include <simd/simd.h>

#include <cstdint>
#include <memory>

namespace vw::client {

/// Native Apple Silicon Metal hardware raytracing 3D world renderer (`MetalRtWorld.metal`).
/// Full visual parity with `LoomPresenter`: 2-layer clouds, cloud shadows, ground-detail atlas +
/// biomes, Atmosphere sky/daylight/haze, Fresnel ocean, smooth primitives, UV textures, and live
/// HW-RT `any_hit` sun shadows, displayed zero-copy via `loom_blit_vertex`/`loom_blit_fragment`.
class MetalRtPresenter {
public:
    MetalRtPresenter(const PipelineFactory& factory, id<MTLDevice> device);
    ~MetalRtPresenter();

    MetalRtPresenter(const MetalRtPresenter&) = delete;
    MetalRtPresenter& operator=(const MetalRtPresenter&) = delete;

    /// Encodes the native Metal HW-RT compute pass directly onto `commands` (zero CPU readback).
    [[nodiscard]] bool render(id<MTLCommandBuffer> commands, const EyePicture& picture,
                              const simd_float4x4& world_from_head,
                              const WorldMoment& moment, const VWSceneUniforms& uniforms,
                              const GroundTextures& ground_textures);

    /// Blits the GPU-traced pixel buffer directly behind the HUD (zero-copy).
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    struct State;
    std::unique_ptr<State> state_;
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLBuffer> active_pixels_ = nil;
    std::uint32_t active_w_ = 0;
    std::uint32_t active_h_ = 0;
};

}  // namespace vw::client
