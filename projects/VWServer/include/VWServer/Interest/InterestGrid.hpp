#pragma once

#include <VWServer/Interest/InterestCell.hpp>
#include <VWServer/World/SessionTable.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Sorts players by the ground they stand on, so that finding who is near looks
/// only at the squares around.
class InterestGrid {
public:
    /// Everyone in one cell.
    struct Group {
        InterestCell cell;
        std::span<const PlayerSession* const> members;
    };

    explicit InterestGrid(float view_distance_metres);

    /// The sessions must not change while the grid is in use.
    void rebuild(const SessionTable& sessions);

    /// The cells with someone in them.
    [[nodiscard]] std::span<const Group> groups() const { return groups_; }

    /// Everyone who may be within view of a player in `centre`, the nearest cells
    /// first. Looks no further out once it has found `enough`.
    [[nodiscard]] std::vector<const PlayerSession*> around(const InterestCell& centre,
                                                           std::size_t enough) const;

private:
    std::int64_t rings_;
    std::vector<const PlayerSession*> members_;
    std::vector<Group> groups_;
};

}  // namespace vw::server
