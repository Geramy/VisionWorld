#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

PipelineFactory::PipelineFactory(id<MTLDevice> device, id<MTLLibrary> library, Formats formats)
    : device_(device), library_(library), formats_(formats) {}

id<MTLRenderPipelineState> PipelineFactory::make_pipeline(NSString* vertex, NSString* fragment,
                                                          Blending blending) const {
    MTLRenderPipelineDescriptor* descriptor = describe(vertex, fragment);
    descriptor.depthAttachmentPixelFormat = formats_.depth;
    descriptor.stencilAttachmentPixelFormat = Formats::ground_beside(formats_.depth);

    MTLRenderPipelineColorAttachmentDescriptor* color = descriptor.colorAttachments[0];
    color.pixelFormat = formats_.color;
    if (blending == Blending::Transparent) {
        color.blendingEnabled = YES;
        color.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
        color.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        color.sourceAlphaBlendFactor = MTLBlendFactorOne;
        color.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    }
    return build(descriptor);
}

PaintablePipeline PipelineFactory::make_paintable(NSString* vertex, NSString* fragment, Blending blending) const {
    return {make_pipeline(vertex, fragment, blending),
            formats_.can_paint ? make_pipeline(vertex, @"painted_fragment", Blending::Opaque) : nil};
}

id<MTLRenderPipelineState> PipelineFactory::make_gaze_pipeline() const {
    if (formats_.gaze == MTLPixelFormatInvalid) {
        return nil;
    }
    MTLRenderPipelineDescriptor* descriptor = describe(@"gaze_area_vertex", @"gaze_area_fragment");
    descriptor.colorAttachments[0].pixelFormat = formats_.gaze;
    return build(descriptor);
}

id<MTLRenderPipelineState> PipelineFactory::make_shadow_pipeline(NSString* vertex) const {
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = vertex;
    descriptor.vertexFunction = [library_ newFunctionWithName:vertex];
    descriptor.fragmentFunction = nil;
    descriptor.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
    descriptor.maxVertexAmplificationCount = 1;
    descriptor.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    return build(descriptor);
}

id<MTLDepthStencilState> PipelineFactory::make_shadow_depth_state() const {
    MTLDepthStencilDescriptor* descriptor = [MTLDepthStencilDescriptor new];
    descriptor.depthCompareFunction = MTLCompareFunctionLessEqual;
    descriptor.depthWriteEnabled = YES;
    return [device_ newDepthStencilStateWithDescriptor:descriptor];
}

MTLRenderPipelineDescriptor* PipelineFactory::describe(NSString* vertex, NSString* fragment) const {
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = fragment;
    descriptor.vertexFunction = [library_ newFunctionWithName:vertex];
    descriptor.fragmentFunction = [library_ newFunctionWithName:fragment];
    descriptor.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
    descriptor.maxVertexAmplificationCount = formats_.view_count;
    return descriptor;
}

id<MTLRenderPipelineState> PipelineFactory::build(MTLRenderPipelineDescriptor* descriptor) const {
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [device_ newRenderPipelineStateWithDescriptor:descriptor
                                                                                  error:&error];
    NSCAssert(pipeline != nil, @"Pipeline %@ failed: %@", descriptor.label, error);
    return pipeline;
}

id<MTLDepthStencilState> PipelineFactory::make_depth_state(DepthUse use) const {
    MTLDepthStencilDescriptor* descriptor = [MTLDepthStencilDescriptor new];
    // Depth is reversed: 1 is near and 0 is infinitely far.
    descriptor.depthCompareFunction =
        use == DepthUse::CoverAll ? MTLCompareFunctionAlways : MTLCompareFunctionGreaterEqual;
    descriptor.depthWriteEnabled = use != DepthUse::TestOnly && use != DepthUse::OnGround;

    // Whoever is in front says whether the ground is seen there: 0 for no, more for yes.
    MTLStencilDescriptor* ground = [MTLStencilDescriptor new];
    if (descriptor.depthWriteEnabled) {
        ground.depthStencilPassOperation =
            use == DepthUse::Ground ? MTLStencilOperationIncrementClamp : MTLStencilOperationZero;
    }
    if (use == DepthUse::OnGround) {
        ground.stencilCompareFunction = MTLCompareFunctionNotEqual;
    }
    descriptor.frontFaceStencil = ground;
    descriptor.backFaceStencil = ground;
    return [device_ newDepthStencilStateWithDescriptor:descriptor];
}

}  // namespace vw::client
