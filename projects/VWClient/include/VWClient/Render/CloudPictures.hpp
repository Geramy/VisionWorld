#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Graphics/GraphicsKind.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::client {

/// The random numbers that the clouds are made of, worked out once instead of for every
/// point. They are the numbers that cloud_noise gives every player for the same weather, so
/// everyone still sees the same clouds.
class CloudPictures {
public:
    CloudPictures(id<MTLDevice> device, id<MTLLibrary> library);

    /// Before anything in `commands` makes clouds. Does nothing in most frames: a picture
    /// holds for at least 40 s of ordinary weather. With GraphicsStep::Low the finest pictures
    /// are not there, which are most of the memory.
    void update(id<MTLCommandBuffer> commands, const VWClouds& clouds, GraphicsStep step);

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

    void make(bool has_finest);

    id<MTLDevice> device_;
    id<MTLComputePipelineState> pipeline_;
    bool has_finest_ = true;
    /// One for each layer of clouds, with one level for each step: the coarsest step last.
    std::array<id<MTLTexture>, VWCloudLayers> layers_;
    std::vector<Picture> pictures_;
};

}  // namespace vw::client
