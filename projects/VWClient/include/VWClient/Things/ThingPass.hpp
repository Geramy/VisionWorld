#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Things/ThingMeshes.hpp>
#include <VWClient/Things/ThingShadows.hpp>
#include <VWClientCore/Scene/SceneList.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstddef>

namespace vw::client {

/// Draws what people built. All things with the same mesh are drawn at once.
class ThingPass {
public:
    ThingPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// `origin` is where the scene begins, and `slot` is that of SceneUniformRing.
    void prepare(const ThingsMoment& things, const wire::WorldPosition& origin, const SceneView& view,
                 std::size_t slot);
    /// What they keep from the sun, for things that were prepared before.
    void prepare_shadows(const WorldGround& ground, const ThingShadows::Sight& sight) {
        shadows_.prepare(list_, scene_, ground, sight, slot_);
    }
    /// After the land and before all that stands on it.
    void encode_shadows(id<MTLRenderCommandEncoder> encoder) const { shadows_.encode(encoder); }
    void encode(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLDevice> device_;
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    ThingMeshes meshes_;
    SceneList list_;
    ThingScene scene_{list_};
    ThingShadows shadows_;
    /// One for each frame in flight. They grow with what is built.
    std::array<id<MTLBuffer>, SceneUniformRing::kFramesInFlight> buffers_{};
    std::size_t slot_ = 0;
};

}  // namespace vw::client
