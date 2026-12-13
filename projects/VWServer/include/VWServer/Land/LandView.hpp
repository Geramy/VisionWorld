#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>
#include <VWShared/Globe/PieceId.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace vw::server {

/// Which land one player has been given, and which they need next.
class LandView {
public:
    /// Starts again when the player's slot has gone to someone else.
    void look_from(const PlayerSession& player, const LandStore& store);

    /// True from when the player comes to another chunk until take_left_behind().
    [[nodiscard]] bool has_moved() const { return has_moved_; }

    /// The nearest chunk the player lacks or has in an old version. Empty when
    /// they have it all.
    [[nodiscard]] std::optional<globe::PieceId> next(const LandStore& store);
    void sent(const TerrainChunk& chunk) { sent_.insert_or_assign(chunk.id(), chunk.version()); }

    /// Forgets the chunks now far behind the player, and returns them.
    [[nodiscard]] std::vector<globe::PieceId> take_left_behind();

    /// One question at a time: while one waits for its answer, others are ignored.
    void ask(const packets::VWLandOverviewRequestPacket& question) {
        question_ = question_.value_or(question);
    }
    [[nodiscard]] const std::optional<packets::VWLandOverviewRequestPacket>& question() const {
        return question_;
    }
    void answered() { question_.reset(); }

    /// Adds to what may be sent now, in bytes. Credit does not pile up.
    void earn(std::int64_t bytes) { credit_ = credit_ > 0 ? bytes : credit_ + bytes; }
    void spend(std::size_t bytes) { credit_ -= static_cast<std::int64_t>(bytes); }
    [[nodiscard]] bool has_credit() const { return credit_ > 0; }

private:
    PlayerId owner_{};
    globe::PieceId centre_{};
    /// All that can be seen from the centre, the nearest first.
    std::vector<globe::PieceId> sight_;
    bool has_moved_ = true;
    std::uint64_t seen_change_count_ = 0;
    /// How many of the chunks in sight, nearest first, the player has for certain.
    std::size_t checked_ = 0;
    std::map<globe::PieceId, std::uint32_t> sent_;
    std::int64_t credit_ = 0;
    std::optional<packets::VWLandOverviewRequestPacket> question_;
};

}  // namespace vw::server
