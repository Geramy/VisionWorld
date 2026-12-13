#pragma once

#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWNature/Land/LandGenerator.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {

/// The land around a player who has no server: untouched, as the generator makes it, near
/// and far like that of a server. Not for the drawing thread, as one step takes some
/// milliseconds.
class HomeLand {
public:
    /// No server's tile has it, so theirs always replace these.
    static constexpr std::uint32_t kTileVersion = 0;

    /// `origin` is drawn at the centre.
    HomeLand(nature::LandGenerator generator, const wire::WorldPosition& origin)
        : generator_(std::move(generator)), origin_(origin), here_(origin) {}

    void stand_at(const wire::WorldPosition& here) { here_ = here; }

    /// Makes one more piece, the nearest land first. False when there is nothing to do, or
    /// when an area is still being worked out.
    bool step();

    /// All land near the player, once it is complete again after they moved on.
    [[nodiscard]] std::optional<LandSnapshot> take_land();
    /// The land further away. Empty when there is nothing new since the last call.
    [[nodiscard]] std::optional<LandSurvey::Tiles> take_tiles();

private:
    [[nodiscard]] bool make_chunk(const TerrainChunkId& id);
    void finish_chunks(const TerrainChunkId& middle);
    [[nodiscard]] bool make_tile();

    nature::LandGenerator generator_;
    wire::WorldPosition origin_;
    wire::WorldPosition here_;
    TerrainMap chunks_;
    /// Where the player was when all chunks in sight were there.
    std::optional<TerrainChunkId> finished_around_;
    bool has_new_chunks_ = false;
    LandSurvey survey_;
    std::uint64_t taken_changes_ = 0;
};

}  // namespace vw::client
