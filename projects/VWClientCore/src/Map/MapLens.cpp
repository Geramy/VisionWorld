#include <VWClientCore/Map/MapLens.hpp>

#include <cmath>

namespace vw::client {

MapLens::MapLens(const Place& middle, float yaw, float reach)
    : middle_(middle), cosine_(std::cos(yaw)), sine_(std::sin(yaw)), reach_(reach) {}

MapPoint MapLens::to_map(const Place& place) const {
    const auto x = (place.x - middle_.x) / reach_;
    const auto z = (place.z - middle_.z) / reach_;
    return {x * cosine_ - z * sine_, -x * sine_ - z * cosine_};
}

MapLens::Place MapLens::to_world(const MapPoint& point) const {
    return {middle_.x + (point.right * cosine_ - point.up * sine_) * reach_,
            middle_.z + (-point.right * sine_ - point.up * cosine_) * reach_};
}

}  // namespace vw::client
