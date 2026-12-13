#include <VWClientCore/Land/HomeLand.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/ChunkSight.hpp>

#include <memory>
#include <utility>
#include <vector>

namespace vw::client {

bool HomeLand::step() {
    const auto middle = TerrainChunkId::containing(here_);
    if (finished_around_ != middle) {
        for (const auto& step : ChunkSight::steps()) {
            const TerrainChunkId id{middle.x + step.x, middle.z + step.z};
            if (id.is_valid() && !chunks_.find(id)) {
                return make_chunk(id);
            }
        }
        finish_chunks(middle);
    }
    survey_.stand_at(here_);
    return make_tile();
}

bool HomeLand::make_chunk(const TerrainChunkId& id) {
    if (!generator_.is_ready(id)) {
        return false;
    }
    chunks_.put(std::make_shared<const TerrainChunk>(generator_.generate(id)));
    return true;
}

void HomeLand::finish_chunks(const TerrainChunkId& middle) {
    finished_around_ = middle;
    has_new_chunks_ = true;
    std::vector<TerrainChunkId> behind;
    for (const auto& [id, chunk] : chunks_) {
        if (!ChunkSight::keeps(id, middle)) {
            behind.push_back(id);
        }
    }
    for (const auto& id : behind) {
        chunks_.remove(id);
    }
}

bool HomeLand::make_tile() {
    const auto question = survey_.next();
    if (!question || !generator_.is_ready(question->tile)) {
        return false;
    }
    const auto made = generator_.generate(question->tile);
    survey_.take(packets::VWLandOverviewPacket{std::make_shared<const OverviewTile>(
        made.id(), kTileVersion,
        std::vector<std::int32_t>{made.heights().begin(), made.heights().end()}, made.water())});
    return true;
}

std::optional<LandSnapshot> HomeLand::take_land() {
    if (!std::exchange(has_new_chunks_, false)) {
        return std::nullopt;
    }
    return LandSnapshot{.visit = 0, .origin = origin_, .chunks = chunks_};
}

std::optional<LandSurvey::Tiles> HomeLand::take_tiles() {
    if (std::exchange(taken_changes_, survey_.change_count()) == survey_.change_count()) {
        return std::nullopt;
    }
    return survey_.tiles();
}

}  // namespace vw::client
