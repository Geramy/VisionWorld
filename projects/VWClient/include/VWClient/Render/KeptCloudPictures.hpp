#pragma once

#include <VWClient/Render/CloudPictures.hpp>
#include <VWClient/Render/KeptCloudsTypes.h>
#include <VWClientCore/Graphics/GraphicsKind.hpp>

#include <array>

namespace vw::client {

/// How much cloud is where, worked out beside the picture and not for every pixel of the sky. Clouds change
/// slowly: while the sky is drawn with one set of pictures, the next set is made part by part. So the chip never waits
/// for a picture that it still reads for the frame before.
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

    using Pictures = std::array<id<MTLTexture>, VWKeptCloudLayers>;

    [[nodiscard]] bool has_jumped(const Moment& now) const;
    /// Makes one part of the pictures that are not shown. There are `sides` parts each way.
    void make(id<MTLCommandBuffer> commands, VWKeepClouds keep, unsigned int sides, unsigned int part) const;

    CloudPictures noise_;
    std::array<id<MTLComputePipelineState>, VWKeptCloudLayers> pipelines_;
    /// One is shown while the other one is made.
    std::array<Pictures, 2> pictures_;
    std::size_t shown_ = 0;
    /// Since these are shown.
    unsigned int frames_ = 0;
    std::optional<Moment> last_;
};

}  // namespace vw::client
