#include <VWServer/Land/LandStore.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/StandingHeight.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace vw::server {

std::uint32_t LandStore::version_of(const globe::PieceId& id) const {
    const auto found = lands_.find(id);
    return found == lands_.end() ? nature::LandMaker::kFirstVersion
                                 : found->second.packet.chunk()->version();
}

const packets::VWTerrainChunkPacket& LandStore::get(const globe::PieceId& id) {
    const auto found = lands_.find(id);
    if (found != lands_.end()) {
        if (found->second.untouched) {
            untouched_.splice(untouched_.begin(), untouched_, *found->second.untouched);
        }
        return found->second.packet;
    }
    drop_longest_unused();
    packets::VWTerrainChunkPacket packet{
        std::make_shared<const TerrainChunk>(maker_.chunk(id))};
    untouched_.push_front(id);
    return lands_.emplace(id, Land{std::move(packet), untouched_.begin()}).first->second.packet;
}

float LandStore::height_at(const wire::WorldPosition& position) const {
    const auto spot = LandSpot::at(position);
    const auto found = lands_.find(spot.piece);
    return found == lands_.end() ? maker_.ground_at(position)
                                 : found->second.packet.chunk()->height_at(spot.column, spot.row);
}

std::optional<float> LandStore::known_height_at(const wire::WorldPosition& position) const {
    const auto spot = LandSpot::at(position);
    const auto found = lands_.find(spot.piece);
    return found == lands_.end() ? maker_.known_ground_at(position)
                                 : found->second.packet.chunk()->height_at(spot.column, spot.row);
}

float LandStore::known_water_at(const wire::WorldPosition& position) const {
    const auto spot = LandSpot::at(position);
    const auto found = lands_.find(spot.piece);
    const auto level = found == lands_.end()
                           ? maker_.known_water_at(position)
                           : found->second.packet.chunk()->water_at(spot.column, spot.row);
    return std::max(level.value_or(kSeaLevelMetres), kSeaLevelMetres);
}

std::optional<float> LandStore::known_footing_at(const wire::WorldPosition& position) const {
    const auto height = known_height_at(position);
    return height ? std::optional{standing_height(*height, known_water_at(position))} : std::nullopt;
}

void LandStore::reshape(const globe::PieceId& id, std::vector<std::int32_t> heights) {
    const auto before = get(id).chunk();
    auto& land = lands_.at(id);
    land.packet = packets::VWTerrainChunkPacket{
        std::make_shared<const TerrainChunk>(
            id, before->version() + 1, std::move(heights), before->water())};
    if (land.untouched) {
        untouched_.erase(*land.untouched);
        land.untouched.reset();
    }
    changed_.put(land.packet.chunk());
    ++change_count_;
}

void LandStore::drop_longest_unused() {
    while (!untouched_.empty() && untouched_.size() >= max_untouched_) {
        lands_.erase(untouched_.back());
        untouched_.pop_back();
    }
}

}  // namespace vw::server
