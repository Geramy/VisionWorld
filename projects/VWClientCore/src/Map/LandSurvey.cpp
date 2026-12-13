#include <VWClientCore/Map/LandSurvey.hpp>

#include <VWClientCore/Land/FarSight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>

namespace vw::client {

void LandSurvey::look_at(const std::optional<MapView>& view) {
    if (view && !is_open_) {
        answered_.clear();
    }
    is_open_ = view.has_value();
    wanted_.clear();
    if (!view) {
        return;
    }
    wanted_ = FarSight::tiles_within(view->reach(), view->middle(), OverviewTile::kFar);
    if (view->reach() <= kNearReachMetres) {
        const auto near = FarSight::tiles_within(view->reach(), view->middle(), OverviewTile::kNear);
        wanted_.insert(wanted_.end(), near.begin(), near.end());
    }
}

void LandSurvey::stand_at(const wire::WorldPosition& here) {
    const auto tile = LandSpot::at(here, OverviewTile::kNear).piece;
    if (standing_on_ != tile) {
        standing_on_ = tile;
        around_ = FarSight::tiles_around(here);
    }
}

std::optional<LandSurvey::Question> LandSurvey::next() const {
    for (const auto* tiles : {&wanted_, &around_}) {
        const auto open = std::ranges::find_if(
            *tiles, [&](const globe::PieceId& tile) { return !answered_.contains(tile); });
        if (open != tiles->end()) {
            const auto known = tiles_.find(*open);
            return Question{*open, known == tiles_.end() ? 0 : known->second->version()};
        }
    }
    return std::nullopt;
}

void LandSurvey::take(const packets::VWLandOverviewPacket& answer) {
    answered_.insert_or_assign(answer.tile(), ++answer_count_);
    if (answer.land()) {
        make_room();
        tiles_.insert_or_assign(answer.tile(), answer.land());
        ++change_count_;
    }
}

bool LandSurvey::is_seen(const globe::PieceId& tile) const {
    return std::ranges::find(wanted_, tile) != wanted_.end() ||
           std::ranges::find(around_, tile) != around_.end();
}

void LandSurvey::make_room() {
    while (tiles_.size() >= kMaxTiles) {
        // The one answered longest ago that nobody looks at.
        auto oldest = tiles_.end();
        auto age = UINT64_MAX;
        for (auto tile = tiles_.begin(); tile != tiles_.end(); ++tile) {
            const auto answered = answered_.find(tile->first);
            const auto at = answered == answered_.end() ? 0 : answered->second;
            if (at < age && !is_seen(tile->first)) {
                oldest = tile;
                age = at;
            }
        }
        if (oldest == tiles_.end()) {
            return;
        }
        answered_.erase(oldest->first);
        tiles_.erase(oldest);
    }
}

}  // namespace vw::client
