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

    /// Traces the 3D world via `LoomWorldTrace` for every eye in `picture` and uploads
    /// the output into a staging texture ready for `encode`. Returns false if unavailable.
    [[nodiscard]] bool render(const EyePicture& picture, const simd_float4x4& world_from_head,
                              const WorldMoment& moment, const VWSceneUniforms& uniforms);

    /// Draws the Loom-traced world texture into the current render pass behind the HUD.
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    struct State;
    std::unique_ptr<State> state_;
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLTexture> frames_ = nil;
    NSUInteger tex_w_ = 0;
    NSUInteger tex_h_ = 0;
};

}  // namespace vw::client
