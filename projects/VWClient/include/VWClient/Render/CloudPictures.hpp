#pragma once

#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// The random numbers that the clouds are made of, worked out once instead of for every
/// point. They are the numbers that cloud_noise gives every player for the same weather, so
/// everyone still sees the same clouds. The finest steps have none, as they would take most of the memory;
/// they are worked out.
class CloudPictures {
public:
    CloudPictures(id<MTLDevice> device, id<MTLLibrary> library);

    /// Before anything in `commands` makes clouds. Does nothing in most frames: a picture
    /// holds for at least a minute of ordinary weather.
    void update(id<MTLCommandBuffer> commands, const VWClouds& clouds);

    /// For the pass that makes clouds of them; see KeptCloudPictures.
    void bind(id<MTLComputeCommandEncoder> encoder) const;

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
    std::vector<Picture> pictures_;
};

}  // namespace vw::client
