#pragma once

#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/WaterPass.hpp>

namespace vw::frame_times {

/// Land, sky and sea at the route's first stop, as build 1755725 drew them. A headset has
/// measured that build, so this picture tells how a Mac's time compares with a headset's.
/// Its shaders lie in `src/Measured` and must not change; see HeadsetPace.
class MeasuredPicture {
public:
    MeasuredPicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                    client::EyeTargets::Size size);

    void encode(id<MTLCommandBuffer> commands) const;

private:
    client::EyeTargets::Size size_;
    client::EyeTargets targets_;
    client::PipelineFactory pipelines_;
    client::GroundTextures ground_textures_;
    client::TerrainPass terrain_;
    client::SkyPass sky_;
    client::WaterPass water_;
};

}  // namespace vw::frame_times
