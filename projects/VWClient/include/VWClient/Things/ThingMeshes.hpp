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
    static constexpr std::size_t kCount = things::kShapes.size() * ShapeMesh::kLevels;

    struct Mesh {
        id<MTLBuffer> points;
        id<MTLBuffer> corners;
        NSUInteger corner_count = 0;
    };

    explicit ThingMeshes(id<MTLDevice> device);

    /// The number of the mesh, below kCount, for a thing that is so far away.
    [[nodiscard]] static std::size_t number_of(things::Shape shape, float metres);

    [[nodiscard]] static things::Shape shape_of(std::size_t number) {
        return things::kShapes[number / ShapeMesh::kLevels].shape;
    }

    [[nodiscard]] const Mesh& at(std::size_t number) const { return meshes_[number]; }

private:
    std::array<Mesh, kCount> meshes_;
};

}  // namespace vw::client
