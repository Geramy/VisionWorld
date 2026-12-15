#include <VWClient/Things/ThingPass.hpp>

#include <VWClient/Models/PackedShaderTypes.h>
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
        model_files_.insert_or_assign(number, form.file);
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
    std::vector<VWPartPose> poses;
    if (!imported_.empty()) {
        for (const auto& group : list_.groups()) {
            const auto file_it = model_files_.find(group.model);
            if (file_it == model_files_.end()) {
                continue;
            }
            const auto mesh = built.meshes != nullptr ? built.meshes->peek(file_it->second) : nullptr;
            for (std::size_t i = group.first; i < group.first + group.count; ++i) {
                auto& inst = drawn.values[i];
                const ThingId tid{(static_cast<std::uint64_t>(inst.color) << 32U) | inst.record};
                if (built.anims != nullptr && mesh &&
                    built.anims->evaluate(tid, *mesh, inst.size, built.now_sec, eval_scratch_)) {
                    const auto base = static_cast<std::uint32_t>(poses.size());
                    for (const auto& p : eval_scratch_) {
                        poses.push_back({.pivot = {p.pivot.x, p.pivot.y, p.pivot.z},
                                         .offset = {p.offset.x, p.offset.y, p.offset.z},
                                         .turn = {p.turn.x, p.turn.y, p.turn.z, p.turn.w}});
                    }
                    inst.record = base + 1U;
                } else {
                    inst.record = 0U;
                }
            }
        }
    }
    if (poses.empty()) {
        poses.push_back({.pivot = {0, 0, 0}, .offset = {0, 0, 0}, .turn = {0, 0, 0, 1}});
    }
    part_poses_ = memory.write(std::span<const VWPartPose>{poses});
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
    part_poses_.bind_to_vertices(encoder, VWBufferIndexModel);
    for (const auto& group : list_.groups()) {
        if (const auto model = imported_.find(group.model); model != imported_.end()) {
            draw(*model->second, group);
        }
    }
}

}  // namespace vw::client
