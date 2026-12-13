#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Things/ThingMeshes.hpp>
#include <VWClient/Things/ThingShadows.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingScene.hpp>
#include <VWClientCore/World/Scene.hpp>

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// Draws what people built. All things with the same mesh are drawn at once.
class ThingPass {
public:
    ThingPass(const PipelineFactory& factory, id<MTLDevice> device);

    void prepare(const ThingsMoment& things, const Scene& scene, const SceneView& view,
                 FrameMemory& memory);
    /// What they keep from the sun, for things that were prepared before.
    void prepare_shadows(const WorldGround& ground, const ThingShadows::Sight& sight,
                         FrameMemory& memory) {
        shadows_.prepare(list_, scene_, ground, sight, memory);
    }
    /// After the land and before all that stands on it.
    void encode_shadows(id<MTLRenderCommandEncoder> encoder) const { shadows_.encode(encoder); }
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThingMeshes meshes_;
    SceneList list_;
    ThingScene scene_{list_};
    ThingShadows shadows_;
    FrameMemory::Place drawn_;
};

}  // namespace vw::client
