#pragma once

#include <VWClient/Models/ImportedModels.hpp>
#include <VWClient/Models/PackedPass.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShadowMapPass.hpp>
#include <VWClient/Things/ThingMeshes.hpp>
#include <VWClient/Things/ThingShadows.hpp>
#include <VWClientCore/Loose/LooseScene.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingScene.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>

#import <Metal/Metal.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>

namespace vw::client {

/// Draws what people built. All things with the same mesh are drawn at once.
class ThingPass {
public:
    ThingPass(const PipelineFactory& factory, id<MTLDevice> device);

    struct Built {
        const ThingsMoment& things;
        /// Boxes stand for what was imported while this is null.
        ImportedModels* models = nullptr;
        /// Physically simulated loose things to draw alongside built things.
        std::span<const ShownThing> loose{};
        const ThingAnimBook* anims = nullptr;
        const loose::ModelMeshBank* meshes = nullptr;
        double now_sec = 0.0;
    };

    void prepare(id<MTLCommandBuffer> commands, const Built& built, const Scene& scene,
                 const SceneView& view, const VWSceneUniforms& uniforms, FrameMemory& memory);
    /// Binds the 2048x2048 directional 3D shadow map for object-on-object and ground shading.
    void bind_shadow_map(id<MTLRenderCommandEncoder> encoder) const { shadow_map_.bind(encoder); }
    /// What they keep from the sun, for things that were prepared before.
    void prepare_shadows(const WorldGround& ground, const ThingShadows::Sight& sight,
                         FrameMemory& memory) {
        shadows_.prepare(list_, scene_, ground, sight, memory);
    }
    /// After the land and before all that stands on it.
    void encode_shadows(id<MTLRenderCommandEncoder> encoder) const { shadows_.encode(encoder); }
    void encode(id<MTLRenderCommandEncoder> encoder) const;
    /// What can be looked through, after everything that is behind it.
    void encode_see_through(id<MTLRenderCommandEncoder> encoder) const;

private:
    void take_in(ImportedModels& models);
    void write_instances(const Built& built, FrameMemory& memory,
                         FrameMemory::Place& drawn, FrameMemory::Place& poses);
    void render_shadow_map(id<MTLCommandBuffer> commands, const Built& built,
                           const VWSceneUniforms& uniforms, FrameMemory& memory);
    /// Calls `draw(PackedModel, SceneGroup)` for each group of imported things.
    template <typename Draw>
    void draw_imported(id<MTLRenderCommandEncoder> encoder, const Draw& draw) const;

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThingMeshes meshes_;
    SceneList list_;
    ThingScene scene_{list_};
    LooseScene loose_{list_, scene_};
    ThingShadows shadows_;
    ShadowMapPass shadow_map_;
    FrameMemory::Place drawn_;
    FrameMemory::Place part_poses_;
    PackedPass packed_;
    /// By their numbers in the list.
    std::map<std::uint32_t, std::shared_ptr<const PackedModel>> imported_;
    std::map<std::uint32_t, Sha256::Digest> model_files_;
    /// Of all that were ever there, as a number in the list stays.
    std::map<Sha256::Digest, std::uint32_t> numbers_;
    std::vector<ThingAnimBook::EvaluatedPose> eval_scratch_;
    const ImportedModels* models_ = nullptr;
};

}  // namespace vw::client
