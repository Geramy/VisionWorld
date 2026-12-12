#include <VWClientCore/Map/LandSurvey.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// The tiles that the round map touches, the ones nearest to its middle first.
std::vector<OverviewTileId> tiles_under(const MapView& view, std::uint8_t level) {
    const auto first = OverviewTileId::containing(level, view.place_at({-1, 1}));
    const auto last = OverviewTileId::containing(level, view.place_at({1, -1}));
    const auto size = static_cast<float>(first.sectors_per_side()) * kSectorSizeMetres;
    struct Near {
        OverviewTileId tile;
        float metres;
    };
    std::vector<Near> found;
    for (auto z = first.z; z <= last.z; ++z) {
        for (auto x = first.x; x <= last.x; ++x) {
            const OverviewTileId tile{.level = level, .x = x, .z = z};
            if (!tile.is_valid()) {
                continue;
            }
            const auto corner = offset_between(view.middle(), tile.corner());
            const auto near_x = std::clamp(0.0F, corner.x(), corner.x() + size);
            const auto near_z = std::clamp(0.0F, corner.z(), corner.z() + size);
            if (const auto metres = std::hypot(near_x, near_z); metres < view.reach()) {
                found.push_back({tile, std::hypot(corner.x() + size / 2, corner.z() + size / 2)});
            }
        }
    }
    std::ranges::stable_sort(found, {}, &Near::metres);
    std::vector<OverviewTileId> tiles;
    for (const auto& [tile, metres] : found) {
        tiles.push_back(tile);
    }
    return tiles;
}

}  // namespace

void LandSurvey::look_at(const std::optional<MapView>& view) {
    if (view && !is_open_) {
        answered_.clear();
    }
    is_open_ = view.has_value();
    wanted_.clear();
    if (!view) {
        return;
    }
    wanted_ = tiles_under(*view, OverviewTileId::kFar);
    if (view->reach() <= kNearReachMetres) {
        const auto near = tiles_under(*view, OverviewTileId::kNear);
        wanted_.insert(wanted_.end(), near.begin(), near.end());
    }
}

std::optional<LandSurvey::Question> LandSurvey::next() const {
    const auto open = std::ranges::find_if(
        wanted_, [&](const OverviewTileId& tile) { return !answered_.contains(tile); });
    if (open == wanted_.end()) {
        return std::nullopt;
    }
    const auto known = tiles_.find(*open);
    return Question{*open, known == tiles_.end() ? 0 : known->second->version()};
}

void LandSurvey::take(const packets::VWLandOverviewPacket& answer) {
    answered_.insert_or_assign(answer.tile(), ++answer_count_);
    if (answer.land()) {
        make_room();
        tiles_.insert_or_assign(answer.tile(), answer.land());
        ++change_count_;
    }
}

void LandSurvey::make_room() {
    while (tiles_.size() >= kMaxTiles) {
        // The one answered longest ago that the map does not show.
        auto oldest = tiles_.end();
        auto age = UINT64_MAX;
        for (auto tile = tiles_.begin(); tile != tiles_.end(); ++tile) {
            const auto answered = answered_.find(tile->first);
            const auto at = answered == answered_.end() ? 0 : answered->second;
            if (at < age && std::ranges::find(wanted_, tile->first) == wanted_.end()) {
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
