#pragma once

#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

namespace vw::client {

/// Draws the ring that fills while the player pinches and holds. Each of the two draws only
/// the rings that belong there, in the space of that name; see FlatSpaces.
class HoldRingPass {
public:
    explicit HoldRingPass(const PipelineFactory& factory);

    void encode_in_room(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring) const;
    void encode_in_view(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring,
                        const PlayerHud& hud);

private:
    void draw(id<MTLRenderCommandEncoder> encoder, simd_float3 eyes, simd_float3 along,
              float progress) const;

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    /// Where the player looked when it began, so that it stays there in their view.
    std::optional<simd_float3> along_;
};

}  // namespace vw::client
