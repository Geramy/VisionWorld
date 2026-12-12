#pragma once

#include <VWClient/Debug/FrameCapture.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/WaterPass.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>

#include <chrono>
#include <span>

namespace vw::client {

/// Draws one picture of the world, for both eyes at once.
class WorldRenderer {
public:
    WorldRenderer(cp_layer_renderer_t layer, id<MTLDevice> device);

    /// `room` is where the player's real room stands, moving at a speed that their
    /// body does not feel.
    void draw(cp_drawable_t drawable, HeadTracker& head, const RoomPlacement& room,
              float metres_per_second, std::span<const AvatarPose> others);

private:
    [[nodiscard]] VWSceneUniforms make_uniforms(cp_drawable_t drawable,
                                                const simd_float4x4& world_from_head) const;
    [[nodiscard]] static MTLRenderPassDescriptor* make_pass(cp_drawable_t drawable);
    static void set_views(id<MTLRenderCommandEncoder> encoder, cp_drawable_t drawable);

    id<MTLCommandQueue> queue_;
    PipelineFactory pipelines_;
    SceneUniformRing uniforms_;
    TerrainPass terrain_;
    AvatarPass avatars_;
    SkyPass sky_;
    WaterPass water_;
    EdgeShadePass edge_shade_;
    FrameCapture capture_;
    std::chrono::steady_clock::time_point started_at_ = std::chrono::steady_clock::now();
};

}  // namespace vw::client
