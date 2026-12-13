#include <VWClientCore/Land/FarChoice.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

bool FarChoice::update(const Tile& tile, const Viewer& viewer, std::size_t& left) {
    /// Where a change is near, it may come so much too late. All of this land is more than a hundred metres away.
    constexpr float kStep = 4.0F;
    constexpr auto kShare = 1.0 / static_cast<double>(FarMesh::kBlocksPerSide);
    if (viewer.walked < next_) {
        return false;
    }
    bool has_changed = false;
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const bool is_new = due_[block] == kNew;
        if (viewer.walked < due_[block] || (!is_new && left == 0)) {
            continue;
        }
        left -= is_new ? 0 : 1;
        const auto column = static_cast<double>(block % FarMesh::kBlocksPerSide);
        const auto row = static_cast<double>(block / FarMesh::kBlocksPerSide);
        const auto part = tile.shape.part(column * kShare, row * kShare, kShare);
        const auto metres = static_cast<float>(part.distance_from(viewer.place));
        const auto looks = metres / viewer.nearness;
        const auto cell = metres < tile.reach ? FarDetail::cell_for(tile.details[block], looks) : 0;
        const auto way = std::min(FarDetail::way_left(tile.details[block], looks) * viewer.nearness,
                                  std::abs(metres - tile.reach));
        due_[block] = viewer.walked + double{std::max(way, kStep)};
        has_changed = has_changed || is_new || cell != cells_[block];
        cells_[block] = static_cast<std::uint8_t>(cell);
    }
    next_ = std::ranges::min(due_);
    return has_changed;
}

}  // namespace vw::client
