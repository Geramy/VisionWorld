#include <VWClient/Render/DrawableViews.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace vw::client {
namespace {

constexpr std::size_t kMaxViews = 2;

}  // namespace

std::size_t DrawableViews::count(cp_drawable_t drawable) {
    return std::min(cp_drawable_get_view_count(drawable), kMaxViews);
}

MTLRenderPassDescriptor* DrawableViews::make_pass(cp_drawable_t drawable) {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    id<MTLTexture> color = cp_drawable_get_color_texture(drawable, 0);
    pass.colorAttachments[0].texture = color;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
    pass.depthAttachment.texture = cp_drawable_get_depth_texture(drawable, 0);
    pass.depthAttachment.loadAction = MTLLoadActionClear;
    pass.depthAttachment.storeAction = MTLStoreActionStore;
    pass.depthAttachment.clearDepth = 0;

    if (cp_drawable_get_rasterization_rate_map_count(drawable) > 0) {
        pass.rasterizationRateMap = cp_drawable_get_rasterization_rate_map(drawable, 0);
    }
    if (color.textureType == MTLTextureType2DArray) {
        pass.renderTargetArrayLength = count(drawable);
    }
    return pass;
}

void DrawableViews::set(id<MTLRenderCommandEncoder> encoder, cp_drawable_t drawable) {
    std::array<MTLViewport, kMaxViews> viewports{};
    std::array<MTLVertexAmplificationViewMapping, kMaxViews> mappings{};
    const auto views = count(drawable);

    for (std::size_t i = 0; i < views; ++i) {
        const auto map = cp_view_get_view_texture_map(cp_drawable_get_view(drawable, i));
        viewports[i] = cp_view_texture_map_get_viewport(map);
        mappings[i] = {.viewportArrayIndexOffset = static_cast<std::uint32_t>(i),
                       .renderTargetArrayIndexOffset = static_cast<std::uint32_t>(i)};
    }
    [encoder setViewports:viewports.data() count:views];
    if (views > 1) {
        [encoder setVertexAmplificationCount:views viewMappings:mappings.data()];
    }
}

}  // namespace vw::client
