#include <VWClient/Things/ThingPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <utility>

namespace vw::client {

static_assert(sizeof(VWThing) == sizeof(SceneInstance) &&
              offsetof(VWThing, material) == offsetof(SceneInstance, record) &&
              offsetof(VWThing, turn) == offsetof(SceneInstance, turn) &&
              offsetof(VWThing, size) == offsetof(SceneInstance, size) &&
              offsetof(VWThing, color) == offsetof(SceneInstance, color));

ThingPass::ThingPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"thing_vertex", @"thing_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      meshes_(device),
      shadows_(factory),
      packed_(factory) {}

void ThingPass::take_in(ImportedModels& models) {
    for (auto& [form, model] : models.take_ready()) {
        const auto known = numbers_.find(form.file);
        const auto number = known != numbers_.end() ? known->second : list_.models().add(model->in_scene());
        numbers_.emplace(form.file, number);
        imported_.insert_or_assign(number, std::move(model));
        scene_.show(form, number);
    }
}

void ThingPass::prepare(const Built& built, const Scene& scene, const SceneView& view,
                        FrameMemory& memory) {
    models_ = built.models;
    if (built.models != nullptr) {
        take_in(*built.models);
    }
    scene_.follow(built.things, scene);
    loose_.follow(built.loose, scene, &built.things);
    if (built.models != nullptr) {
        built.models->want(scene_.take_unknown());
        const auto left = scene_.let_go(std::chrono::steady_clock::now());
        for (const auto& form : left) {
            imported_.erase(numbers_.at(form.file));
        }
        built.models->let_go(left);
    }
    list_.look(view);
    const auto count = list_.count();
    if (count == 0) {
        return;
    }
    const auto drawn = memory.take<SceneInstance>(count);
    list_.write(drawn.values);
    drawn_ = drawn.place;
}

void ThingPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    if (list_.count() == 0) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setFrontFacingWinding:MTLWindingCounterClockwise];
    [encoder setCullMode:MTLCullModeBack];
    drawn_.bind_to_vertices(encoder, VWBufferIndexThings);
    for (const auto& group : list_.groups()) {
        const auto* shape = scene_.shape_of(group.model);
        if (shape == nullptr) {
            continue;
        }
        const auto& mesh = meshes_.at(*shape, group.level);
        [encoder setVertexBuffer:mesh.points offset:0 atIndex:VWBufferIndexVertices];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:mesh.corner_count
                             indexType:MTLIndexTypeUInt16
                           indexBuffer:mesh.corners
                     indexBufferOffset:0
                         instanceCount:group.count
                            baseVertex:0
                          baseInstance:group.first];
    }
    [encoder setCullMode:MTLCullModeNone];
    draw_imported(encoder, [&](const PackedModel& model, const SceneGroup& group) {
        packed_.encode(encoder, model, group);
    });
}

void ThingPass::encode_see_through(id<MTLRenderCommandEncoder> encoder) const {
    draw_imported(encoder, [&](const PackedModel& model, const SceneGroup& group) {
        packed_.encode_see_through(encoder, model, group);
    });
}

template <typename Draw>
void ThingPass::draw_imported(id<MTLRenderCommandEncoder> encoder, const Draw& draw) const {
    if (imported_.empty() || models_ == nullptr || list_.count() == 0) {
        return;
    }
    models_->bind(encoder);
    drawn_.bind_to_vertices(encoder, VWBufferIndexThings);
    for (const auto& group : list_.groups()) {
        if (const auto model = imported_.find(group.model); model != imported_.end()) {
            draw(*model->second, group);
        }
    }
}

}  // namespace vw::client
