#include <VWClientCore/Land/HomeLand.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <memory>
#include <utility>
#include <vector>

namespace vw::client {

bool HomeLand::step() {
    const auto middle = LandSpot::at(here_).piece;
    if (finished_around_ != middle) {
        for (const auto& id : LandSight::around(middle)) {
            if (!chunks_.find(id)) {
                return make_chunk(id);
            }
        }
        finish_chunks(middle);
    }
    survey_.stand_at(here_);
    return make_tile();
}

bool HomeLand::make_chunk(const globe::PieceId& id) {
    if (!maker_.is_ready(id)) {
        return false;
    }
    chunks_.put(std::make_shared<const TerrainChunk>(maker_.chunk(id)));
    return true;
}

void HomeLand::finish_chunks(const globe::PieceId& middle) {
    finished_around_ = middle;
    has_new_chunks_ = true;
    std::vector<globe::PieceId> behind;
    for (const auto& [id, chunk] : chunks_) {
        if (!LandSight::keeps(id, middle)) {
            behind.push_back(id);
        }
    }
    for (const auto& id : behind) {
        chunks_.remove(id);
    }
}

bool HomeLand::make_tile() {
    const auto question = survey_.next();
    if (!question || !maker_.is_ready(question->tile, nature::Need::Later)) {
        return false;
    }
    const auto made = maker_.tile(question->tile);
    survey_.take(packets::VWLandOverviewPacket{std::make_shared<const OverviewTile>(
        made.id(), kTileVersion,
        std::vector<std::int32_t>{made.heights().begin(), made.heights().end()}, made.water())});
    return true;
}

std::optional<LandSnapshot> HomeLand::take_land() {
    if (!std::exchange(has_new_chunks_, false)) {
        return std::nullopt;
    }
    return LandSnapshot{.visit = 0, .chunks = chunks_};
}

std::optional<LandSurvey::Tiles> HomeLand::take_tiles() {
    if (std::exchange(taken_changes_, survey_.change_count()) == survey_.change_count()) {
        return std::nullopt;
    }
    return survey_.tiles();
}

}  // namespace vw::client
