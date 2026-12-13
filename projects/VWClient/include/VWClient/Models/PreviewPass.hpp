#pragma once

#include <VWClient/Land/BorderPass.hpp>
#include <VWClient/Models/ModelPass.hpp>
#include <VWClientCore/Import/PreviewDesk.hpp>

#include <optional>

namespace vw::client {

/// Draws a file that the player may import, with a line of light around it.
class PreviewPass {
public:
    static constexpr float kMarkMetres = 0.12F;

    PreviewPass(const PipelineFactory& factory, id<MTLDevice> device);

    struct Sight {
        /// May be null.
        const PreviewMoment* preview;
        /// Where the point is that all places are measured from.
        const wire::WorldPosition& origin;
        simd_float3 eye;
        const ViewBounds& bounds;
    };

    void encode(id<MTLRenderCommandEncoder> encoder, const Sight& sight) const;
    /// After everything that is behind it.
    void encode_see_through(id<MTLRenderCommandEncoder> encoder, const Sight& sight);

private:
    ModelPass models_;
    BorderPass mark_;
};

}  // namespace vw::client
