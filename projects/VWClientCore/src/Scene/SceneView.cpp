#include <VWClientCore/Scene/SceneView.hpp>

#include <cmath>
#include <cstddef>

namespace vw::client {
namespace {

using Side = CellSight::Side;

Side row_of(const SceneView::Matrix& matrix, std::size_t row) {
    return {matrix[row], matrix[4 + row], matrix[8 + row], matrix[12 + row]};
}

/// Where `share` of the row reaches as far as the last row does.
Side side_of(const Side& last, const Side& row, float share) {
    const Side side{last.x + share * row.x, last.y + share * row.y, last.z + share * row.z,
                    last.away + share * row.away};
    const auto scale = 1.0F / std::hypot(side.x, side.y, side.z);
    return {side.x * scale, side.y * scale, side.z * scale, side.away * scale};
}

CellSight::Eye eye_of(const SceneView::Matrix& matrix) {
    const auto across = row_of(matrix, 0);
    const auto up = row_of(matrix, 1);
    const auto last = row_of(matrix, 3);
    return {side_of(last, across, 1.0F), side_of(last, across, -1.0F), side_of(last, up, 1.0F),
            side_of(last, up, -1.0F)};
}

}  // namespace

SceneView::SceneView(const avatar::Vector3& viewer, std::span<const Matrix> eyes, float pixels)
    : scene_{.eyes = {eye_of(eyes.front()), eye_of(eyes.back())},
             .viewer = viewer,
             .stand = {},
             .pixels = pixels} {}

CellSight SceneView::from(const SceneStand& stand) const {
    auto sight = scene_;
    sight.stand = stand;
    sight.viewer = stand.inside_of(scene_.viewer);
    const auto back = stand.turn.inverse();
    for (auto& eye : sight.eyes) {
        for (auto& side : eye) {
            const auto way = back.turn({side.x, side.y, side.z});
            side = {way.x, way.y, way.z, side.inside(stand.place.x, stand.place.y, stand.place.z)};
        }
    }
    return sight;
}

}  // namespace vw::client
