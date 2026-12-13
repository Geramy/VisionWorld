#include <VWClient/Things/ThingMeshes.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClient/Things/ThingShaderTypes.h>

#include <algorithm>
#include <iterator>
#include <vector>

namespace vw::client {
namespace {

/// From so far on, the next coarser level looks the same.
constexpr std::array kCoarserFrom{64.0F, 128.0F};
static_assert(kCoarserFrom.size() == ShapeMesh::kLevels - 1);

std::size_t place_of(things::Shape shape) {
    const auto found = std::ranges::find(things::kShapes, shape, &things::ShapeFacts::shape);
    return static_cast<std::size_t>(found - things::kShapes.begin());
}

}  // namespace

ThingMeshes::ThingMeshes(id<MTLDevice> device) {
    for (std::size_t number = 0; number < kCount; ++number) {
        const ShapeMesh mesh{things::kShapes[number / ShapeMesh::kLevels].shape,
                             number % ShapeMesh::kLevels};
        std::vector<VWThingPoint> points;
        std::ranges::transform(mesh.points(), std::back_inserter(points), [](const auto& point) {
            return VWThingPoint{{point.place.x, point.place.y, point.place.z},
                                {point.normal.x, point.normal.y, point.normal.z}};
        });
        meshes_[number] = {.points = upload(device, points),
                           .corners = upload(device, mesh.corners()),
                           .corner_count = mesh.corners().size()};
    }
}

std::size_t ThingMeshes::number_of(things::Shape shape, float metres) {
    const auto level = std::ranges::count_if(kCoarserFrom, [&](float from) { return metres >= from; });
    return place_of(shape) * ShapeMesh::kLevels + static_cast<std::size_t>(level);
}

}  // namespace vw::client
