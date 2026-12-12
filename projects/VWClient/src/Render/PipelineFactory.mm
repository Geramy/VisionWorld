#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {
namespace {

PipelineFactory::Formats formats_of(cp_layer_renderer_t layer) {
    const auto configuration = cp_layer_renderer_get_configuration(layer);
    return {cp_layer_renderer_configuration_get_color_format(configuration),
            cp_layer_renderer_configuration_get_depth_format(configuration),
            cp_layer_renderer_properties_get_view_count(cp_layer_renderer_get_properties(layer))};
}

}  // namespace

PipelineFactory::PipelineFactory(cp_layer_renderer_t layer, id<MTLDevice> device)
    : PipelineFactory(device, [device newDefaultLibrary], formats_of(layer)) {}

PipelineFactory::PipelineFactory(id<MTLDevice> device, id<MTLLibrary> library, Formats formats)
    : device_(device), library_(library), formats_(formats) {}

id<MTLRenderPipelineState> PipelineFactory::make_pipeline(NSString* vertex, NSString* fragment,
                                                          Blending blending) const {
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = fragment;
    descriptor.vertexFunction = [library_ newFunctionWithName:vertex];
    descriptor.fragmentFunction = [library_ newFunctionWithName:fragment];
    descriptor.depthAttachmentPixelFormat = formats_.depth;
    descriptor.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
    descriptor.maxVertexAmplificationCount = formats_.view_count;

    MTLRenderPipelineColorAttachmentDescriptor* color = descriptor.colorAttachments[0];
    color.pixelFormat = formats_.color;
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
