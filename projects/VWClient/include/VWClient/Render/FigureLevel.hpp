#pragma once

#include <VWClient/Avatar/FigureMesh.hpp>
#include <VWClient/Render/Upload.hpp>

namespace vw::client {

/// The figure with as many triangles as it needs up to some distance.
struct FigureLevel {
    FigureLevel(id<MTLDevice> device, float cell_metres, float up_to_metres)
        : FigureLevel(device, FigureMesh{cell_metres}, up_to_metres) {}

    FigureLevel(id<MTLDevice> device, const FigureMesh& mesh, float up_to_metres)
        : vertices(upload(device, mesh.vertices(), @"Simple figures: points")),
          indices(upload(device, mesh.indices(), @"Simple figures: triangles")),
          index_count(mesh.indices().size()),
          up_to_metres(up_to_metres) {}

    id<MTLBuffer> vertices;
    id<MTLBuffer> indices;
    NSUInteger index_count;
    float up_to_metres;
};

}  // namespace vw::client
