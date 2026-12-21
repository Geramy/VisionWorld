#pragma once

#include <VWClient/Render/EyePicture.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/WorldMoment.hpp>

#import <Metal/Metal.h>
#include <simd/simd.h>

#include <memory>

namespace vw::client {

/// Experimental 100% Loom GPU compute 3D world renderer for Apple M5 (`apple10.metallib`).
/// When selected via Settings -> Graphics (`RendererBackend = loom`), replaces the Metal 3D
/// world passes while keeping HUD, maps, and SwiftUI menus layered cleanly on top.
class LoomPresenter {
public:
    LoomPresenter(const PipelineFactory& factory, id<MTLDevice> device);
    ~LoomPresenter();

    LoomPresenter(const LoomPresenter&) = delete;
    LoomPresenter& operator=(const LoomPresenter&) = delete;

    /// Traces the 3D world via `LoomWorldTrace` directly into a GPU buffer and encodes a
    /// GPU-to-GPU wait event on `commands` (zero CPU readback or staging texture copy).
    [[nodiscard]] bool render(id<MTLCommandBuffer> commands, const EyePicture& picture,
                              const simd_float4x4& world_from_head,
                              const WorldMoment& moment, const VWSceneUniforms& uniforms);

    /// Draws the Loom-traced GPU pixel buffer directly behind the HUD (zero-copy).
    void encode(id<MTLRenderCommandEncoder> encoder) const;

    /// Signals completion of the Metal display pass so its pixel slot can be safely reused.
    void after_encode(id<MTLCommandBuffer> commands);

private:
    struct State;
    std::unique_ptr<State> state_;
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLBuffer> active_pixels_ = nil;
    std::uint32_t active_w_ = 0;
    std::uint32_t active_h_ = 0;
    bool active_fovea_ = false;
};

}  // namespace vw::client
