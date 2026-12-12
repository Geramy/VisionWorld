#include <VWClientCore/Map/MapView.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::client {

void MapView::pull(const MapPoint& by) {
    middle_ = place_at({-by.right, -by.up});
}

void MapView::zoom(float factor) {
    reach_ = std::clamp(reach_ / factor, kNearestMetres, kFurthestMetres);
}

wire::WorldPosition MapView::place_at(const MapPoint& point) const {
    return moved_by(middle_, {point.right * reach_, 0, -point.up * reach_});
}

MapLens MapView::lens(const wire::WorldPosition& origin) const {
    const auto middle = offset_between(origin, middle_);
    return {{middle.x(), middle.z()}, 0.0F, reach_};
}

}  // namespace vw::client
