#pragma once

#include <VWClient/Render/CloudPictures.hpp>
#include <VWClient/Render/KeptCloudsTypes.h>
#include <VWClientCore/Graphics/GraphicsKind.hpp>

#include <array>

namespace vw::client {

/// How much cloud is where, worked out beside the picture and not for every pixel of the sky. Clouds change
/// slowly: in each picture one point of 16 or 64 is made anew, so that all are younger than a second.
/// Wind and walking only change where the sky reads, so they cost nothing.
class KeptCloudPictures {
public:
    KeptCloudPictures(id<MTLDevice> device, id<MTLLibrary> library);

    /// Before anything in `commands` draws the sky. Makes all points at once when the weather or the place
    /// has jumped. With GraphicsStep::Low the clouds have fewer details.
    void update(id<MTLCommandBuffer> commands, const VWSceneUniforms& scene, GraphicsStep step);

    /// For everything that draws the sky or mirrors it after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    struct Moment {
        VWClouds clouds;
        simd_float2 middle;
        GraphicsStep step;
    };

    [[nodiscard]] bool has_jumped(const Moment& now) const;

    CloudPictures noise_;
    std::array<id<MTLComputePipelineState>, VWKeptCloudLayers> pipelines_;
    std::array<id<MTLTexture>, VWKeptCloudLayers> pictures_;
    std::optional<Moment> last_;
    unsigned int turn_ = 0;
};

}  // namespace vw::client
