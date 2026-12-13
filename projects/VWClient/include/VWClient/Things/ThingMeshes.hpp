#pragma once

#include <VWClientCore/Things/ShapeMesh.hpp>
#include <VWShared/Things/Shape.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstddef>

namespace vw::client {

/// All shapes in all levels of detail, in the memory of the graphics chip.
class ThingMeshes {
public:
    struct Mesh {
        id<MTLBuffer> points;
        id<MTLBuffer> corners;
        NSUInteger corner_count = 0;
    };

    explicit ThingMeshes(id<MTLDevice> device);

    [[nodiscard]] const Mesh& at(const things::ShapeFacts& shape, std::size_t level) const {
        return meshes_[static_cast<std::size_t>(&shape - things::kShapes.data())][level];
    }

private:
    /// In the order of things::kShapes.
    std::array<std::array<Mesh, ShapeMesh::kLevels>, things::kShapes.size()> meshes_;
};

}  // namespace vw::client
