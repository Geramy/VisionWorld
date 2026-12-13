#include <VWServer/Land/LandView.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <utility>

namespace vw::server {

void LandView::look_from(const PlayerSession& player, const LandStore& store) {
    const auto centre = LandSpot::at(player.avatar().position()).piece;
    if (owner_ != player.player()) {
        *this = {};
        owner_ = player.player();
    } else if (centre == centre_ && seen_change_count_ == store.change_count()) {
        return;
    }
    if (centre != centre_ || sight_.empty()) {
        sight_ = LandSight::around(centre);
    }
    centre_ = centre;
    seen_change_count_ = store.change_count();
    has_moved_ = true;
    checked_ = 0;
}

std::optional<globe::PieceId> LandView::next(const LandStore& store) {
    for (; checked_ < sight_.size(); ++checked_) {
        const auto& piece = sight_[checked_];
        const auto sent = sent_.find(piece);
        if (sent == sent_.end() || sent->second != store.version_of(piece)) {
            return piece;
        }
    }
    return std::nullopt;
}

std::vector<globe::PieceId> LandView::take_left_behind() {
    std::vector<globe::PieceId> behind;
    if (!std::exchange(has_moved_, false)) {
        return behind;
    }
    std::erase_if(sent_, [&](const auto& entry) {
        const auto is_behind = !LandSight::keeps(entry.first, centre_);
        if (is_behind) {
            behind.push_back(entry.first);
        }
        return is_behind;
    });
    return behind;
}

}  // namespace vw::server
