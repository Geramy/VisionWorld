#pragma once

#include <VWClient/Models/ModelShaderTypes.h>

#import <Metal/Metal.h>

#include <cstddef>
#include <vector>

namespace vw::client {

/// A model from a file, in the memory of the graphics chip.
struct ModelDrawing {
    struct Material {
        VWModelMaterial look;
        /// Blank where `look` says that there is none.
        id<MTLTexture> colors;
        id<MTLTexture> slopes;
        bool is_see_through = false;
        bool has_two_sides = false;
    };
    struct Part {
        NSUInteger first_corner = 0;
        NSUInteger corner_count = 0;
        std::size_t material = 0;
    };
    struct Level {
        id<MTLBuffer> points;
        id<MTLBuffer> corners;
        std::vector<Part> parts;
    };

    /// The finest first.
    std::vector<Level> levels;
    std::vector<Material> materials;
};

}  // namespace vw::client
