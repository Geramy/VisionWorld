#include <VWServer/Land/LandStore.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <memory>
#include <utility>

namespace vw::server {

std::uint32_t LandStore::version_of(const TerrainChunkId& id) const {
    const auto found = lands_.find(id);
    return found == lands_.end() ? LandGenerator::kFirstVersion
                                 : found->second.packet.chunk()->version();
}

const packets::VWTerrainChunkPacket& LandStore::get(const TerrainChunkId& id) {
    const auto found = lands_.find(id);
    if (found != lands_.end()) {
        if (found->second.untouched) {
            untouched_.splice(untouched_.begin(), untouched_, *found->second.untouched);
        }
        return found->second.packet;
    }
    drop_longest_unused();
    packets::VWTerrainChunkPacket packet{
        std::make_shared<const TerrainChunk>(generator_.generate(id))};
    untouched_.push_front(id);
    return lands_.emplace(id, Land{std::move(packet), untouched_.begin()}).first->second.packet;
}

float LandStore::height_at(const wire::WorldPosition& position) const {
    const auto id = TerrainChunkId::containing(position);
    const auto inside = offset_between(id.corner(), position);
    const auto found = lands_.find(id);
    return found == lands_.end()
               ? generator_.ground_at(id, inside.x(), inside.z())
               : found->second.packet.chunk()->height_at(inside.x(), inside.z());
}

std::optional<float> LandStore::known_height_at(const wire::WorldPosition& position) const {
    const auto id = TerrainChunkId::containing(position);
    const auto inside = offset_between(id.corner(), position);
    const auto found = lands_.find(id);
    return found == lands_.end()
               ? generator_.known_ground_at(id, inside.x(), inside.z())
               : found->second.packet.chunk()->height_at(inside.x(), inside.z());
}

void LandStore::reshape(const TerrainChunkId& id, std::vector<std::int32_t> heights) {
    const auto version = get(id).chunk()->version() + 1;
    auto& land = lands_.at(id);
    land.packet = packets::VWTerrainChunkPacket{
        std::make_shared<const TerrainChunk>(id, version, std::move(heights))};
    if (land.untouched) {
        untouched_.erase(*land.untouched);
        land.untouched.reset();
    }
    changed_.insert_or_assign(id, land.packet.chunk());
    ++change_count_;
}

void LandStore::drop_longest_unused() {
    while (!untouched_.empty() && untouched_.size() >= max_untouched_) {
        lands_.erase(untouched_.back());
        untouched_.pop_back();
    }
}

}  // namespace vw::server
