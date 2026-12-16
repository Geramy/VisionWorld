#pragma once

#include <VWClient/Render/PaintablePipeline.hpp>

#import <Metal/Metal.h>

namespace vw::client {

enum class Blending { Opaque, Transparent };
enum class DepthUse {
    TestAndWrite,
    /// The same for land, where shadows may lie. See GroundMask.
    Ground,
    TestOnly,
    /// For shadows, which lie on nothing but the ground.
    OnGround,
    /// For what is fixed in the view: over everything else, and written without a test.
    CoverAll
};

/// Builds the GPU pipelines, all matching the formats of what is drawn into.
class PipelineFactory {
public:
    struct Formats {
        MTLPixelFormat color;
        MTLPixelFormat depth;
        NSUInteger view_count;
        /// Invalid where the device does not follow the eyes.
        MTLPixelFormat gaze = MTLPixelFormatInvalid;
        /// Only for a measuring run, as it makes more pipelines.
        bool can_paint = false;

        /// Of the GroundMask. A simulator cannot keep it apart from the depth.
        [[nodiscard]] static constexpr MTLPixelFormat ground_beside(MTLPixelFormat depth) {
            return depth == MTLPixelFormatDepth32Float_Stencil8 ? depth : MTLPixelFormatStencil8;
        }
    };

    PipelineFactory(id<MTLDevice> device, id<MTLLibrary> library, Formats formats);

    [[nodiscard]] id<MTLRenderPipelineState> make_pipeline(NSString* vertex, NSString* fragment,
                                                           Blending blending) const;
    [[nodiscard]] PaintablePipeline make_paintable(NSString* vertex, NSString* fragment, Blending blending) const;
    [[nodiscard]] id<MTLLibrary> library() const { return library_; }
    /// For GazeAreas. Nil where the device does not follow the eyes.
    [[nodiscard]] id<MTLRenderPipelineState> make_gaze_pipeline() const;
    /// Depth-only pipeline for the 3D directional shadow map (`Depth32Float`, single view).
    [[nodiscard]] id<MTLRenderPipelineState> make_shadow_pipeline(NSString* vertex) const;
    /// Less-or-equal depth write state for forward-Z shadow map rendering.
    [[nodiscard]] id<MTLDepthStencilState> make_shadow_depth_state() const;
    [[nodiscard]] id<MTLDepthStencilState> make_depth_state(DepthUse use) const;

private:
    [[nodiscard]] MTLRenderPipelineDescriptor* describe(NSString* vertex,
                                                        NSString* fragment) const;
    [[nodiscard]] id<MTLRenderPipelineState> build(MTLRenderPipelineDescriptor* descriptor) const;

    id<MTLDevice> device_;
    id<MTLLibrary> library_;
    Formats formats_;
};

}  // namespace vw::client
