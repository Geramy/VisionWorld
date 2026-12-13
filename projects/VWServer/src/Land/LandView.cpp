#include <VWServer/Land/LandView.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/ChunkSight.hpp>

#include <utility>

namespace vw::server {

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
    const auto& steps = ChunkSight::steps();
    for (; checked_ < steps.size(); ++checked_) {
        const TerrainChunkId id{centre_.x + steps[checked_].x, centre_.z + steps[checked_].z};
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
        const auto is_behind = !ChunkSight::keeps(entry.first, centre_);
        if (is_behind) {
            behind.push_back(entry.first);
        }
        return is_behind;
    });
    return behind;
}

}  // namespace vw::server
