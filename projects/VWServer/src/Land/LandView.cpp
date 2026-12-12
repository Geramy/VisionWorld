#include <VWServer/Land/LandView.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <utility>

namespace vw::server {
namespace {

std::int64_t distance_squared(const TerrainChunkId& a, const TerrainChunkId& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
}

/// A player keeps land for one chunk further than they see, so that walking to
/// and fro over an edge sends nothing again.
constexpr auto kSeen = LandView::kRadius * (LandView::kRadius + 1);
constexpr auto kKept = (LandView::kRadius + 1) * (LandView::kRadius + 2);

/// The steps to every chunk in sight, the nearest first.
std::vector<TerrainChunkId> steps_by_distance() {
    std::vector<TerrainChunkId> steps;
    for (auto z = -LandView::kRadius; z <= LandView::kRadius; ++z) {
        for (auto x = -LandView::kRadius; x <= LandView::kRadius; ++x) {
            if (distance_squared({x, z}, {}) <= kSeen) {
                steps.push_back({x, z});
            }
        }
    }
    std::ranges::stable_sort(steps, {}, [](const auto& step) { return distance_squared(step, {}); });
    return steps;
}

}  // namespace

void LandView::look_from(const PlayerSession& player, const LandStore& store) {
    const auto centre = TerrainChunkId::containing(player.avatar().position());
    if (owner_ != player.player()) {
        *this = {};
        owner_ = player.player();
    } else if (centre == centre_ && seen_change_count_ == store.change_count()) {
        return;
    }
    centre_ = centre;
    seen_change_count_ = store.change_count();
    has_moved_ = true;
    checked_ = 0;
}

std::optional<TerrainChunkId> LandView::next(const LandStore& store) {
    static const auto kSteps = steps_by_distance();
    for (; checked_ < kSteps.size(); ++checked_) {
        const TerrainChunkId id{centre_.x + kSteps[checked_].x, centre_.z + kSteps[checked_].z};
        const auto sent = sent_.find(id);
        if (id.is_valid() && (sent == sent_.end() || sent->second != store.version_of(id))) {
            return id;
        }
    }
    return std::nullopt;
}

std::vector<TerrainChunkId> LandView::take_left_behind() {
    std::vector<TerrainChunkId> behind;
    if (!std::exchange(has_moved_, false)) {
        return behind;
    }
    std::erase_if(sent_, [&](const auto& entry) {
        const auto is_behind = distance_squared(entry.first, centre_) > kKept;
        if (is_behind) {
            behind.push_back(entry.first);
        }
        return is_behind;
    });
    return behind;
}

}  // namespace vw::server
