#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

PipelineFactory::PipelineFactory(cp_layer_renderer_t layer, id<MTLDevice> device)
    : device_(device), library_([device newDefaultLibrary]) {
    const auto configuration = cp_layer_renderer_get_configuration(layer);
    color_format_ = cp_layer_renderer_configuration_get_color_format(configuration);
    depth_format_ = cp_layer_renderer_configuration_get_depth_format(configuration);
    view_count_ = cp_layer_renderer_properties_get_view_count(cp_layer_renderer_get_properties(layer));
}

id<MTLRenderPipelineState> PipelineFactory::make_pipeline(NSString* vertex, NSString* fragment,
                                                          Blending blending) const {
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = fragment;
    descriptor.vertexFunction = [library_ newFunctionWithName:vertex];
    descriptor.fragmentFunction = [library_ newFunctionWithName:fragment];
    descriptor.depthAttachmentPixelFormat = depth_format_;
    descriptor.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
    descriptor.maxVertexAmplificationCount = view_count_;

    MTLRenderPipelineColorAttachmentDescriptor* color = descriptor.colorAttachments[0];
    color.pixelFormat = color_format_;
    if (blending == Blending::Transparent) {
        color.blendingEnabled = YES;
        color.sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
        color.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        color.sourceAlphaBlendFactor = MTLBlendFactorOne;
        color.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    }

    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [device_ newRenderPipelineStateWithDescriptor:descriptor
                                                                                  error:&error];
    NSCAssert(pipeline != nil, @"Pipeline %@ failed: %@", fragment, error);
    return pipeline;
}

id<MTLDepthStencilState> PipelineFactory::make_depth_state(DepthUse use) const {
    MTLDepthStencilDescriptor* descriptor = [MTLDepthStencilDescriptor new];
    // Depth is reversed: 1 is near and 0 is infinitely far.
    descriptor.depthCompareFunction =
        use == DepthUse::CoverAll ? MTLCompareFunctionAlways : MTLCompareFunctionGreaterEqual;
    descriptor.depthWriteEnabled = use != DepthUse::TestOnly;
    return [device_ newDepthStencilStateWithDescriptor:descriptor];
}

}  // namespace vw::client
