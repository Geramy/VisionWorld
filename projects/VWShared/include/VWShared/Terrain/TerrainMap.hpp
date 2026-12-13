#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>

namespace vw {

/// The pieces of land someone knows. The server and the headset ask it the same
/// question, so they agree on where the ground is.
class TerrainMap {
public:
    /// Replaces the chunk that was there.
    void put(std::shared_ptr<const TerrainChunk> chunk);
    void remove(const globe::PieceId& id) { chunks_.erase(id); }

    /// Null when that land is unknown.
    [[nodiscard]] std::shared_ptr<const TerrainChunk> find(const globe::PieceId& id) const;

    /// Metres above height 0. Empty when that land is unknown.
    [[nodiscard]] std::optional<float> height_at(const wire::WorldPosition& position) const;

    /// Where the surface of the water is, whether or not the land is above it: that of a
    /// river or a lake, or else that of the sea.
    [[nodiscard]] float water_at(const wire::WorldPosition& position) const;

    [[nodiscard]] std::size_t size() const { return chunks_.size(); }
    [[nodiscard]] auto begin() const { return chunks_.begin(); }
    [[nodiscard]] auto end() const { return chunks_.end(); }

private:
    std::map<globe::PieceId, std::shared_ptr<const TerrainChunk>> chunks_;
};

}  // namespace vw
