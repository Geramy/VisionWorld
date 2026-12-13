#include <VWClient/Render/EyePicture.hpp>

namespace vw::client {

MTLRenderPassDescriptor* EyePicture::make_pass() const {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = color;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
    pass.depthAttachment.texture = depth;
    pass.depthAttachment.loadAction = MTLLoadActionClear;
    pass.depthAttachment.storeAction =
        depth.storageMode == MTLStorageModeMemoryless ? MTLStoreActionDontCare : MTLStoreActionStore;
    pass.depthAttachment.clearDepth = 0;
    pass.stencilAttachment.texture = ground;
    pass.stencilAttachment.loadAction = MTLLoadActionClear;
    pass.stencilAttachment.storeAction = MTLStoreActionDontCare;
    pass.rasterizationRateMap = rates;
    stamps.attach(pass);
    if (color.textureType == MTLTextureType2DArray) {
        pass.renderTargetArrayLength = eye_count;
    }
    return pass;
}

void EyePicture::set_views(id<MTLRenderCommandEncoder> encoder) const {
    std::array<MTLViewport, kMostEyes> viewports{};
    std::array<MTLVertexAmplificationViewMapping, kMostEyes> mappings{};
    for (std::size_t i = 0; i < eye_count; ++i) {
        viewports[i] = eyes[i].viewport;
        mappings[i] = {.viewportArrayIndexOffset = static_cast<std::uint32_t>(i),
                       .renderTargetArrayIndexOffset = static_cast<std::uint32_t>(i)};
    }
    [encoder setViewports:viewports.data() count:eye_count];
    if (eye_count > 1) {
        [encoder setVertexAmplificationCount:eye_count viewMappings:mappings.data()];
    }
}

}  // namespace vw::client
