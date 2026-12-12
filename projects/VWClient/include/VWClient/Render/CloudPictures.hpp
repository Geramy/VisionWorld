#pragma once

#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// The random numbers that the clouds are made of, worked out once instead of in every
/// pixel. They are the numbers that cloud_noise gives every player for the same weather, so
/// everyone still sees the same clouds.
class CloudPictures {
public:
    CloudPictures(id<MTLDevice> device, id<MTLLibrary> library);

    /// Before anything in `commands` draws the sky. Does nothing in most frames: a picture
    /// holds for at least 40 s of ordinary weather.
    void update(id<MTLCommandBuffer> commands, const VWClouds& clouds);

    /// For everything that draws the sky or mirrors it after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;

private:
    struct Moment {
        std::uint32_t seed;
        std::uint32_t now;
        bool operator==(const Moment&) const = default;
    };
    struct Picture {
        /// One level of its layer.
        id<MTLTexture> numbers;
        /// Detail `step` of its layer of clouds. Finer ones change faster.
        std::uint32_t layer;
        std::uint32_t step;
        std::optional<Moment> drawn;
    };

    id<MTLComputePipelineState> pipeline_;
    /// One for each layer of clouds, with one level for each step: the coarsest step last.
    std::array<id<MTLTexture>, VWCloudLayers> layers_;
    std::array<Picture, VWLowCloudSteps + VWHighCloudSteps> pictures_;
};

}  // namespace vw::client
