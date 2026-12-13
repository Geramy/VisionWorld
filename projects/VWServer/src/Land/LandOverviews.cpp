#include <VWServer/Land/LandOverviews.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace vw::server {
namespace {

/// Takes over the heights of a chunk that someone changed, its edges included.
void lay_over(std::vector<std::int32_t>& heights, const globe::PieceId& tile,
              const TerrainChunk& chunk) {
    // Each piece is cut in two along both sides for the next finer level.
    const auto chunks_along = 1U << (chunk.id().level - tile.level);
    const auto step = std::size_t{chunks_along};
    const auto per_chunk = std::size_t{globe::PieceId::kCells} / step;
    const auto left = std::size_t{chunk.id().column - tile.column * chunks_along} * per_chunk;
    const auto top = std::size_t{chunk.id().row - tile.row * chunks_along} * per_chunk;
    for (std::size_t row = 0; row <= per_chunk; ++row) {
        for (std::size_t column = 0; column <= per_chunk; ++column) {
            const auto metres = chunk.sample(column * step, row * step);
            heights[(top + row) * OverviewTile::kSamplesPerSide + left + column] =
                static_cast<std::int32_t>(
                    std::lround(metres / OverviewTile::height_unit(tile.level)));
        }
    }
}

}  // namespace

std::uint32_t LandOverviews::version_of(const globe::PieceId& id) const {
    return nature::LandMaker::kFirstVersion + store_.changed().under(id).change_count;
}

bool LandOverviews::has_ready(const globe::PieceId& id) const {
    const auto found = tiles_.find(id);
    return found != tiles_.end() && found->second.packet.land()->version() == version_of(id);
}

const packets::VWLandOverviewPacket& LandOverviews::get(const globe::PieceId& id) {
    if (!has_ready(id)) {
        tiles_.erase(id);
        drop_longest_unused();
        tiles_.emplace(id, Overview{make(id)});
    }
    auto& overview = tiles_.at(id);
    overview.last_use = ++use_count_;
    return overview.packet;
}

packets::VWLandOverviewPacket LandOverviews::make(const globe::PieceId& id) const {
    const auto untouched = store_.maker().tile(id);
    std::vector<std::int32_t> heights{untouched.heights().begin(), untouched.heights().end()};
    for (const auto& [place, chunk] : store_.changed().under(id).chunks) {
        lay_over(heights, id, *chunk);
    }
    return packets::VWLandOverviewPacket{
        std::make_shared<const OverviewTile>(id, version_of(id), std::move(heights),
                                             untouched.water())};
}

void LandOverviews::drop_longest_unused() {
    while (!tiles_.empty() && tiles_.size() >= max_tiles_) {
        tiles_.erase(std::ranges::min_element(
            tiles_, {}, [](const auto& entry) { return entry.second.last_use; }));
    }
}

}  // namespace vw::server
