#include <VWClientCore/Land/KeptGround.hpp>

#include <cmath>
#include <tuple>

namespace vw::client {

void KeptGround::move_to(const LandSpot& player) {
    if (patch_ != player.piece.patch) {
        patch_ = player.piece.patch;
        forget();
    }
    x_ = static_cast<double>(player.piece.column) * globe::PieceId::kCells + static_cast<double>(player.column);
    z_ = static_cast<double>(player.piece.row) * globe::PieceId::kCells + static_cast<double>(player.row);
    for (std::size_t ring = 0; ring < first_.size(); ++ring) {
        const auto first = [&](double place) {
            return std::llround(place / KeptTile::cells_of(ring)) - KeptTile::kPerSide / 2;
        };
        const KeptTile begins{ring, first(x_), first(z_)};
        if (first_[ring] != begins) {
            first_[ring] = begins;
            is_settled_ = false;
        }
    }
}

void KeptGround::forget() {
    for (auto& slot : slots_) {
        slot.source.reset();
    }
    is_settled_ = false;
}

void KeptGround::sort_wanted(std::size_t most) {
    const auto urgency = [](const Wanted& wanted) {
        return std::tuple{!wanted.is_missing, KeptTile::kRings - wanted.tile.ring, wanted.cells};
    };
    const auto chosen = wanted_.begin() + static_cast<std::ptrdiff_t>(std::min(most, wanted_.size()));
    std::ranges::partial_sort(wanted_, chosen, {}, urgency);
}

void KeptGround::measure_reach() {
    for (const auto& first : first_) {
        const auto size = KeptTile::cells_of(first.ring);
        const auto to_edge = [&](double place, std::int64_t number) {
            const auto low = static_cast<double>(number) * size;
            return std::min(place - low, low + static_cast<double>(KeptTile::kPerSide) * size - place);
        };
        reach_[first.ring] = std::min(to_edge(x_, first.x), to_edge(z_, first.z));
    }
    for (const auto& tile : missing_) {
        reach_[tile.ring] = std::min(reach_[tile.ring], tile.distance_from(x_, z_));
    }
}

}  // namespace vw::client
