#include <VWClient/Things/ThingPass.hpp>

#include <VWClient/Models/PackedShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include <algorithm>
#include <array>
#include <bit>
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
      shadow_map_(factory, device),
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

void ThingPass::prepare(id<MTLCommandBuffer> commands, const Built& built, const Scene& scene,
                        const SceneView& view, const VWSceneUniforms& uniforms, FrameMemory& memory) {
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
    if (commands != nil && uniforms.shadow_strength > 0.0F) {
        render_shadow_map(commands, built, uniforms, memory);
    }
    list_.look(view);
    write_instances(built, memory, drawn_, part_poses_);
}

void ThingPass::write_instances(const Built& built, FrameMemory& memory,
                                FrameMemory::Place& out_drawn, FrameMemory::Place& out_poses) {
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
    out_poses = memory.write(std::span<const VWPartPose>{poses});
    out_drawn = drawn.place;
}

void ThingPass::render_shadow_map(id<MTLCommandBuffer> commands, const Built& built,
                                  const VWSceneUniforms& uniforms, FrameMemory& memory) {
    const std::array<SceneView::Matrix, 1> sun_mat{std::bit_cast<SceneView::Matrix>(uniforms.shadow_from_world)};
    const SceneView sun_view{{uniforms.middle_eye.x, uniforms.middle_eye.y, uniforms.middle_eye.z},
                             sun_mat, 600.0F};
    list_.look(sun_view);
    id<MTLRenderCommandEncoder> encoder = shadow_map_.begin(commands);
    if (list_.count() > 0) {
        FrameMemory::Place sh_drawn{};
        FrameMemory::Place sh_poses{};
        write_instances(built, memory, sh_drawn, sh_poses);
        memory.write(std::span{&uniforms, 1}).bind_to_vertices(encoder, VWBufferIndexScene);
        sh_drawn.bind_to_vertices(encoder, VWBufferIndexThings);
        [encoder setRenderPipelineState:shadow_map_.thing_pipeline()];
        [encoder setCullMode:MTLCullModeNone];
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
        if (!imported_.empty()) {
            [encoder setRenderPipelineState:shadow_map_.packed_pipeline()];
            sh_poses.bind_to_vertices(encoder, VWBufferIndexModel);
            for (const auto& group : list_.groups()) {
                if (const auto model = imported_.find(group.model); model != imported_.end()) {
                    packed_.encode_shadow_depth(encoder, *model->second, group);
                }
            }
        }
    }
    [encoder endEncoding];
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
