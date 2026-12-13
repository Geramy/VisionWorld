#include <VWClient/Things/ThingMeshes.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClient/Things/ThingShaderTypes.h>

#include <algorithm>
#include <iterator>
#include <vector>

namespace vw::client {

ThingMeshes::ThingMeshes(id<MTLDevice> device) {
    for (std::size_t shape = 0; shape < meshes_.size(); ++shape) {
        for (std::size_t level = 0; level < ShapeMesh::kLevels; ++level) {
            const ShapeMesh mesh{things::kShapes[shape].shape, level};
            std::vector<VWThingPoint> points;
            std::ranges::transform(mesh.points(), std::back_inserter(points), [](const auto& point) {
                return VWThingPoint{{point.place.x, point.place.y, point.place.z},
                                    {point.normal.x, point.normal.y, point.normal.z}};
            });
            meshes_[shape][level] = {.points = upload(device, points, @"Things: points"),
                                     .corners = upload(device, mesh.corners(), @"Things: triangles"),
                                     .corner_count = mesh.corners().size()};
        }
    }
}

}  // namespace vw::client
