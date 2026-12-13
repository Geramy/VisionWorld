#pragma once

#include <VWClient/Render/ShaderTypes.h>

#import <Metal/Metal.h>

#include <array>

namespace vw::client {

/// The random numbers that decide where grass, soil and patches lie, worked out once
/// instead of in every pixel of land. They are the numbers that hash() gives, so the ground
/// looks the same with them and without.
class GroundNoise {
public:
    GroundNoise(id<MTLDevice> device, id<MTLLibrary> library);

    /// For everything that draws land after this.
    void bind(id<MTLRenderCommandEncoder> encoder) const;
    void bind(id<MTLComputeCommandEncoder> encoder) const;

private:
    std::array<id<MTLTexture>, VWGroundNoises> numbers_;
};

}  // namespace vw::client
