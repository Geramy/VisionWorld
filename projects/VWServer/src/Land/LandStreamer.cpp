#include <VWServer/Land/LandStreamer.hpp>

namespace vw::server {

void LandStreamer::ask(const PlayerSession& player,
                       const packets::VWLandOverviewRequestPacket& question) {
    auto& view = view_of(player);
    // Otherwise a newcomer's question would go with the last owner of the slot.
    view.look_from(player, store_);
    view.ask(question);
}

bool LandStreamer::may_make_unless(bool is_ready) {
    if (is_ready) {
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
