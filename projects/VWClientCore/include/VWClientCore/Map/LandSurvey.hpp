#pragma once

#include <VWClientCore/Map/MapView.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace vw::client {

/// Finds out how the world looks from far above, as far as the large map shows it and as
/// far as the player sees; see FarSight. It asks for one tile at a time: first coarse
/// ones, so that there is soon something to see, then finer ones from the middle outwards.
/// The map goes first.
class LandSurvey {
public:
    using Tiles = std::map<globe::PieceId, std::shared_ptr<const OverviewTile>>;

    /// Beyond this, finer tiles would show nothing that an eye can tell apart.
    static constexpr float kNearReachMetres = 2'200.0F;
    /// One takes about 67 kB.
    static constexpr std::size_t kMaxTiles = 128;

    struct Question {
        globe::PieceId tile;
        /// The version at hand, or 0.
        std::uint32_t known_version = 0;
    };

    /// What the map shows now, or nothing while it is closed. When it opens again, the
    /// tiles at hand are asked for once more, as someone may have changed the land.
    void look_at(const std::optional<MapView>& view);

    /// Where the player is. Cheap while they stay on the same tile.
    void stand_at(const wire::WorldPosition& here);

    /// What to ask next. Empty when all is there that anyone looks at.
    [[nodiscard]] std::optional<Question> next() const;

    void take(const packets::VWLandOverviewPacket& answer);

    [[nodiscard]] const Tiles& tiles() const { return tiles_; }
    /// Grows with every change to tiles().
    [[nodiscard]] std::uint64_t change_count() const { return change_count_; }

private:
    [[nodiscard]] bool is_seen(const globe::PieceId& tile) const;
    void make_room();

    std::vector<globe::PieceId> wanted_;
    bool is_open_ = false;
    std::optional<globe::PieceId> standing_on_;
    std::vector<globe::PieceId> around_;
    Tiles tiles_;
    /// Tiles answered since the map opened, also those that do not exist.
    std::map<globe::PieceId, std::uint64_t> answered_;
    std::uint64_t answer_count_ = 0;
    std::uint64_t change_count_ = 0;
};

}  // namespace vw::client
