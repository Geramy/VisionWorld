#include <VWClientCore/Map/MapSheet.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

bool MapSheet::update(const MapLens::Place& middle, float reach, bool has_new_land,
                      float seconds) {
    seconds_since_drawn_ += seconds;
    is_outdated_ = is_outdated_ || has_new_land;
    const bool must_move = !covers(middle, reach);
    if (!must_move && !(is_outdated_ && seconds_since_drawn_ >= kPauseSeconds)) {
        return false;
    }
    // On whole pixels, so a new sheet looks exactly like the old one.
    const auto snapped = [](float metres) { return std::round(metres / kPixelMetres) * kPixelMetres; };
    middle_ = {snapped(middle.x), snapped(middle.z)};
    is_outdated_ = false;
    seconds_since_drawn_ = 0.0F;
    return true;
}

bool MapSheet::covers(const MapLens::Place& middle, float reach) const {
    // Smaller copies of the sheet, for maps that show much land, blur its edge.
    constexpr float kEdgeMetres = 8.0F * kPixelMetres;
    return middle_ && std::max(std::abs(middle.x - middle_->x), std::abs(middle.z - middle_->z)) +
                              reach + kEdgeMetres <=
                          kMetres / 2;
}

void MapSheet::carry(const SceneMove& move) {
    if (middle_) {
        const auto moved = move(wire::Vec3{middle_->x, 0.0F, middle_->z});
        middle_ = {moved.x(), moved.z()};
    }
}

MapLens::Place MapSheet::on_sheet(const MapLens::Place& place) const {
    return {(place.x - middle_->x) / kMetres + 0.5F, (place.z - middle_->z) / kMetres + 0.5F};
}

}  // namespace vw::client
