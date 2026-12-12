#pragma once

#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteHud.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/CloudPictures.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/FrameParts.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/NamePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/WaterPass.hpp>

#include <vector>

namespace vw::client {

/// Draws a stop of the route for two eyes, as WorldRenderer does, but to memory. It needs
/// no headset.
class RoutePicture {
public:
    using Size = EyeTargets::Size;

    /// `resources` is the folder that holds the pictures of the ground.
    RoutePicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources, Size size);

    /// `shown_at` is in seconds and only moves the people. Pictures with the same time are
    /// the same.
    void encode(id<MTLCommandBuffer> commands, const RouteStop& stop, FrameParts parts,
                double shown_at = 0.0);

    [[nodiscard]] const EyeTargets& targets() const { return targets_; }

private:
    /// They are read on another thread, and simple figures stand in for them until then.
    void wait_for_people() const;
    [[nodiscard]] static std::vector<AvatarPose> people_at(const RouteStop& stop);

    Size size_;
    EyeTargets targets_;
    PipelineFactory pipelines_;
    GroundTextures ground_textures_;
    GroundTextures even_ground_;
    CloudPictures clouds_;
    GroundNoise ground_noise_;
    TerrainPass terrain_;
    AvatarPass avatars_;
    const RouteStop* last_stop_ = nullptr;
    SkyPass sky_;
    WaterPass water_;
    NamePass names_;
    EdgeShadePass edge_shade_;
    RouteHud hud_;
};

}  // namespace vw::client
