#pragma once

#include <VWNature/Land/LandGenerator.hpp>
#include <VWServer/Land/ChangedLand.hpp>
#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace vw::server {

/// The land as it is now, packed and ready to send. Land that nobody changed is
/// made when someone needs it, and dropped again when memory runs short.
class LandStore {
public:
    /// One untouched chunk takes about 75 kB.
    static constexpr std::size_t kMaxUntouchedChunks = 2'048;

    explicit LandStore(const nature::LandGenerator& generator,
                       std::size_t max_untouched = kMaxUntouchedChunks)
        : generator_(generator), max_untouched_(max_untouched) {}

    [[nodiscard]] bool has_ready(const TerrainChunkId& id) const { return lands_.contains(id); }

    /// Makes nothing, because land that is not at hand was never changed.
    [[nodiscard]] std::uint32_t version_of(const TerrainChunkId& id) const;

    /// The reference stays valid until the next call.
    [[nodiscard]] const packets::VWTerrainChunkPacket& get(const TerrainChunkId& id);

    /// True when get() does not have to wait until an area is worked out. Otherwise has it
    /// worked out, so ask again later.
    [[nodiscard]] bool is_ready(const TerrainChunkId& id) const {
        return has_ready(id) || generator_.is_ready(id);
    }

    /// The height of the ground in metres. Makes no land, but waits when that area was not
    /// worked out yet.
    [[nodiscard]] float height_at(const wire::WorldPosition& position) const;

    /// The same, but empty instead of waiting. For everything that runs in a tick.
    [[nodiscard]] std::optional<float> known_height_at(const wire::WorldPosition& position) const;

    /// Where the surface of the water is, whether or not the land is above it: that of a
    /// river or a lake, or else that of the sea. Never waits.
    [[nodiscard]] float known_water_at(const wire::WorldPosition& position) const;

    /// Where the feet of someone are who stands or swims there. Empty where
    /// known_height_at() is.
    [[nodiscard]] std::optional<float> known_footing_at(const wire::WorldPosition& position) const;

    /// Gives a chunk new heights, in centimetres, under a new version. Its water
    /// stays. Whoever
    /// changes an edge must change the neighbour that shares it.
    void reshape(const TerrainChunkId& id, std::vector<std::int32_t> heights);

    /// The chunks that someone changed, as they are now.
    [[nodiscard]] const ChangedLand& changed() const { return changed_; }

    [[nodiscard]] const nature::LandGenerator& generator() const { return generator_; }

    /// Grows with every change to any land.
    [[nodiscard]] std::uint64_t change_count() const { return change_count_; }

private:
    struct Land {
        packets::VWTerrainChunkPacket packet;
        /// Where the chunk stands in `untouched_`. Empty once someone changed it.
        std::optional<std::list<TerrainChunkId>::iterator> untouched;
    };

    void drop_longest_unused();

    nature::LandGenerator generator_;
    std::size_t max_untouched_;
    std::map<TerrainChunkId, Land> lands_;
    /// The most recently used first.
    std::list<TerrainChunkId> untouched_;
    ChangedLand changed_;
    std::uint64_t change_count_ = 0;
};

}  // namespace vw::server
