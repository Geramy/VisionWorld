#pragma once

#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWNature/Planet/LandMaker.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {

/// The land around a player who has no server: untouched, as the planet has it, near
/// and far like that of a server. Not for the drawing thread, as one step takes some
/// milliseconds.
class HomeLand {
public:
    /// No server's tile has it, so theirs always replace these.
    static constexpr std::uint32_t kTileVersion = 0;

    /// `here` is where the player is at first.
    HomeLand(nature::LandMaker maker, const wire::WorldPosition& here)
        : maker_(std::move(maker)), here_(here) {}

    void stand_at(const wire::WorldPosition& here) { here_ = here; }

    /// Makes one more piece, the nearest land first. False when there is nothing to do, or
    /// when an area is still being worked out.
    bool step();

    /// All land near the player, once it is complete again after they moved on.
    [[nodiscard]] std::optional<LandSnapshot> take_land();
    /// The land further away. Empty when there is nothing new since the last call.
    [[nodiscard]] std::optional<LandSurvey::Tiles> take_tiles();

private:
    [[nodiscard]] bool make_chunk(const globe::PieceId& id);
    void finish_chunks(const globe::PieceId& middle);
    [[nodiscard]] bool make_tile();

    nature::LandMaker maker_;
    wire::WorldPosition here_;
    TerrainMap chunks_;
    /// Where the player was when all chunks in sight were there.
    std::optional<globe::PieceId> finished_around_;
    bool has_new_chunks_ = false;
    LandSurvey survey_;
    std::uint64_t taken_changes_ = 0;
};

}  // namespace vw::client
