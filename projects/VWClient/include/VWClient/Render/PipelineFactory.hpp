#pragma once

#import <CompositorServices/CompositorServices.h>
#import <Metal/Metal.h>

namespace vw::client {

enum class Blending { Opaque, Transparent };
enum class DepthUse {
    TestAndWrite,
    TestOnly,
    /// For what is fixed in the view: over everything else, and written without a test.
    CoverAll
};

/// Builds the GPU pipelines, all matching the formats of one layer.
class PipelineFactory {
public:
    struct Formats {
        MTLPixelFormat color;
        MTLPixelFormat depth;
        NSUInteger view_count;
        /// Invalid where the layer has no tracking areas.
        MTLPixelFormat gaze = MTLPixelFormatInvalid;
    };

    PipelineFactory(cp_layer_renderer_t layer, id<MTLDevice> device);
    /// For pictures that no layer shows.
    PipelineFactory(id<MTLDevice> device, id<MTLLibrary> library, Formats formats);

    [[nodiscard]] id<MTLRenderPipelineState> make_pipeline(NSString* vertex, NSString* fragment,
                                                           Blending blending) const;
    [[nodiscard]] id<MTLLibrary> library() const { return library_; }
    /// For GazeAreas. Nil where the layer has no tracking areas.
    [[nodiscard]] id<MTLRenderPipelineState> make_gaze_pipeline() const;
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
