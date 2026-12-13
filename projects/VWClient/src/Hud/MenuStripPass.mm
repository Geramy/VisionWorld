#include <VWClient/Hud/MenuStripPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

#include <cmath>

namespace vw::client {

MenuStripPass::MenuStripPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"menu_strip_vertex", @"menu_strip_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)) {}

void MenuStripPass::encode(id<MTLRenderCommandEncoder> encoder, const ViewPlace& first,
                           const ViewPlace& last, float radius, float opacity) const {
    /// In radii of a button: from above the discs to below the names.
    constexpr float kAbove = 1.3F;
    constexpr float kBelow = 1.95F;
    constexpr NSUInteger kSteps = 24;
    const auto metres = simd_length(first.centre);
    const auto lower = [&](const ViewPlace& button) {
        return simd_normalize(button.centre - button.up * (radius * (kBelow - kAbove) / 2));
    };
    const auto left = lower(first);
    const auto right = lower(last);
    const auto across = simd_cross(right, left);
    if (simd_length(across) < 1e-4F) {
        return;
    }
    const VWMenuStrip strip{.left = left,
                            .right = right,
                            .up = simd_normalize(across),
                            .metres = metres,
                            .half_height = std::atan(radius * (kAbove + kBelow) / 2 / metres),
                            .opacity = opacity};
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&strip length:sizeof(strip) atIndex:VWBufferIndexMenuStrip];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:2 * (kSteps + 1)];
}

}  // namespace vw::client
