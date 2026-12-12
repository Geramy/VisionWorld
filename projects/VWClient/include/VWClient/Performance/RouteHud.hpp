#pragma once

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Hud/HoldRingPass.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/SignPass.hpp>
#include <VWClient/Map/LargeMapPass.hpp>
#include <VWClient/Map/MapPass.hpp>
#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/TerrainPass.hpp>

#include <span>

namespace vw::client {

/// The maps, a sign and the ring of a long pinch, as WorldRenderer draws them. The clock
/// and the buttons at the side are missing, as a Mac cannot paint their pictures.
class RouteHud {
public:
    RouteHud(const PipelineFactory& factory, id<MTLDevice> device, EyeTargets::Size size);

    /// Call before the frame's render pass begins.
    void prepare(id<MTLCommandBuffer> commands, const RouteStop& stop, const VWSceneUniforms& uniforms,
                 std::span<const AvatarPose> people, const TerrainPass& terrain);
    void encode(id<MTLRenderCommandEncoder> encoder, const RouteStop& stop);

private:
    [[nodiscard]] VWFlatSpace space() const;

    EyeTargets::Size size_;
    PlayerHud hud_;
    MapPass map_;
    LargeMapPass large_map_;
    SignNews news_;
    SignPass sign_;
    HoldRingPass ring_;
    simd_float4x4 room_from_head_ = matrix_identity_float4x4;
    double shown_at_ = 0.0;
};

}  // namespace vw::client
