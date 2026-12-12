#include <VWServer/Land/LandStreamer.hpp>

namespace vw::server {

bool LandStreamer::may_use(const TerrainChunkId& id) {
    if (store_.has_ready(id)) {
        return true;
    }
    if (new_chunks_left_ == 0) {
        return false;
    }
    --new_chunks_left_;
    return true;
}

LandView& LandStreamer::view_of(const PlayerSession& player) {
    if (player.slot() >= views_.size()) {
        views_.resize(player.slot() + 1);
    }
    return views_[player.slot()];
}

}  // namespace vw::server
