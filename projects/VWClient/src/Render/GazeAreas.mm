#include <VWClient/Render/GazeAreas.hpp>

namespace vw::client {

GazeAreas::GazeAreas(const PipelineFactory& factory) : pipeline_(factory.make_gaze_pipeline()) {}

void GazeAreas::begin_frame(cp_drawable_t drawable) {
    drawable_ = drawable;
    areas_.clear();
}

void GazeAreas::add(std::uint64_t name, VWGazeArea area) {
    if (!is_supported()) {
        return;
    }
    if (cp_tracking_area_t tracked = cp_drawable_add_tracking_area(drawable_, name)) {
        cp_tracking_area_add_automatic_hover_effect(tracked);
        area.number = cp_tracking_area_get_render_value(tracked);
        areas_.push_back(area);
    }
}

void GazeAreas::add(std::uint64_t name, const RoundTarget& disc) {
    const auto vector = [](const wire::Vec3& v) { return simd_float3{v.x(), v.y(), v.z()}; };
    const auto up = vector(disc.up);
    add(name, {vector(disc.centre), vector(disc.right), up, simd_length(up), 0});
}

MTLRenderPassDescriptor* GazeAreas::make_pass(MTLRenderPassDescriptor* pass) const {
    MTLRenderPassDescriptor* own = [pass copy];
    own.colorAttachments[0].texture = cp_drawable_get_tracking_areas_texture(drawable_, 0);
    own.colorAttachments[0].loadAction = MTLLoadActionClear;
    own.colorAttachments[0].storeAction = MTLStoreActionStore;
    own.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    own.depthAttachment = nil;
    own.stencilAttachment = nil;
    return own;
}

void GazeAreas::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:pipeline_];
    for (const auto& area : areas_) {
        [encoder setVertexBytes:&area length:sizeof(area) atIndex:VWBufferIndexGazeArea];
        [encoder setFragmentBytes:&area length:sizeof(area) atIndex:VWBufferIndexGazeArea];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    }
}

}  // namespace vw::client
