#pragma once

#include <VWClientCore/Land/KeptTile.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace vw::client {

/// Which parts of the look of the ground are kept in pictures, and which have to be made next.
/// The pictures lie as rings around the player, each twice as wide and half as fine as the one
/// inside it. They wrap around, so walking on makes only the land that comes into reach.
class KeptGround {
public:
    /// What a tile was made from. Another one means that the land has changed.
    using Source = std::shared_ptr<const void>;

    /// Where the player is. Land on another patch of the ball is left out, as its cells do not go on
    /// from those here.
    void move_to(const LandSpot& player);

    /// Nothing counts as made any more.
    void forget();

    /// The land may have changed: look at every tile again.
    void look_again() { is_settled_ = false; }

    /// The next tiles to make, at most `most`: what is missing before what has changed, and wide
    /// rings before fine ones, so there is always something to see. They count as made from now
    /// on. `source_of` gives the source of a piece, or null while its land is unknown.
    template <typename SourceOf>
    [[nodiscard]] std::span<const KeptTile> renew(std::size_t most, const SourceOf& source_of);

    /// So many cells from the player, along x and along z, all of a ring can be shown.
    [[nodiscard]] double reach(std::size_t ring) const { return reach_[ring]; }

private:
    static constexpr std::size_t kPerRing = static_cast<std::size_t>(KeptTile::kPerSide * KeptTile::kPerSide);

    struct Slot {
        KeptTile tile{};
        /// Null before anything was made here.
        Source source;
    };
    struct Wanted {
        KeptTile tile;
        Source source;
        bool is_missing;
        double cells;
    };

    /// Calls `use` with each tile that belongs around the player.
    template <typename Use>
    void each_tile(const Use& use) const;
    [[nodiscard]] Slot& slot_of(const KeptTile& tile) { return slots_[tile.ring * kPerRing + tile.slot()]; }
    [[nodiscard]] const Slot& slot_of(const KeptTile& tile) const {
        return slots_[tile.ring * kPerRing + tile.slot()];
    }
    [[nodiscard]] bool is_there(const KeptTile& tile) const {
        const auto& slot = slot_of(tile);
        return slot.source != nullptr && slot.tile == tile;
    }
    void sort_wanted(std::size_t most);
    void measure_reach();

    std::uint8_t patch_ = 0;
    double x_ = 0.0;
    double z_ = 0.0;
    /// The first tile of each ring along x and z.
    std::array<KeptTile, KeptTile::kRings> first_{};
    /// Ring after ring. Too large for the stack, where those who draw live.
    std::vector<Slot> slots_ = std::vector<Slot>(KeptTile::kRings * kPerRing);
    std::array<double, KeptTile::kRings> reach_{};
    std::vector<Wanted> wanted_;
    std::vector<KeptTile> next_;
    /// Around the player, but not made.
    std::vector<KeptTile> missing_;
    bool is_settled_ = false;
};

template <typename Use>
void KeptGround::each_tile(const Use& use) const {
    for (const auto& first : first_) {
        for (std::int64_t z = 0; z < KeptTile::kPerSide; ++z) {
            for (std::int64_t x = 0; x < KeptTile::kPerSide; ++x) {
                use(KeptTile{first.ring, first.x + x, first.z + z});
            }
        }
    }
}

template <typename SourceOf>
std::span<const KeptTile> KeptGround::renew(std::size_t most, const SourceOf& source_of) {
    next_.clear();
    if (!is_settled_) {
        wanted_.clear();
        missing_.clear();
        // Neighbours mostly lie on the same piece.
        globe::PieceId piece{};
        Source source = source_of(piece);
        each_tile([&](const KeptTile& tile) {
            if (tile.piece(patch_) != piece) {
                piece = tile.piece(patch_);
                source = source_of(piece);
            }
            const bool is_missing = !is_there(tile);
            if (source == nullptr && is_missing) {
                missing_.push_back(tile);
            } else if (source != nullptr && (is_missing || slot_of(tile).source != source)) {
                wanted_.push_back({tile, source, is_missing, tile.distance_from(x_, z_)});
            }
        });
        is_settled_ = wanted_.size() <= most;
        sort_wanted(most);
        for (const auto& wanted : std::span{wanted_}.first(std::min(most, wanted_.size()))) {
            slot_of(wanted.tile) = {wanted.tile, wanted.source};
            next_.push_back(wanted.tile);
        }
        for (const auto& wanted : std::span{wanted_}.subspan(next_.size())) {
            if (wanted.is_missing) {
                missing_.push_back(wanted.tile);
            }
        }
    }
    measure_reach();
    return next_;
}

}  // namespace vw::client
