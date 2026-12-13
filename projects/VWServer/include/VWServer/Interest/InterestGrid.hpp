#pragma once

#include <VWServer/Interest/InterestCell.hpp>
#include <VWServer/World/SessionTable.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Sorts players by where they are, so that finding who is near looks only at the cells
/// around. Who is where changes only when somebody comes to another cell, so whoever keeps
/// lists of people around only needs the arrivals.
class InterestGrid {
public:
    /// Everyone in one cell.
    struct Group {
        InterestCell cell;
        std::span<const PlayerSession* const> members;
        /// How many people around() finds in all.
        std::size_t count_around = 0;
    };

    explicit InterestGrid(float view_distance_metres);

    /// How many cells lie between two people who are so far from each other, at most.
    [[nodiscard]] static std::int64_t rings_for(float metres);

    /// The sessions must not change while the grid is in use. What it finds lies where the
    /// table has it, and people stay at one address there until they leave.
    void rebuild(const SessionTable& sessions);

    /// The cells with someone in them.
    [[nodiscard]] std::span<const Group> groups() const { return groups_; }

    /// Everyone who may be within view of a player in `centre`, the nearest cells
    /// first. Looks no further out once it has found `enough`.
    [[nodiscard]] std::vector<const PlayerSession*> around(const InterestCell& centre,
                                                           std::size_t enough) const;
    /// Everyone in the cells up to so many rings around, in no order.
    [[nodiscard]] std::vector<const PlayerSession*> within(const InterestCell& centre, std::int64_t rings) const;

    /// Who came into the world or to another cell since the rebuild() before the last one.
    [[nodiscard]] std::span<const PlayerSession* const> arrivals() const { return arrivals_; }
    [[nodiscard]] bool has_arrived(const PlayerSession& session) const { return placed_[session.slot()].is_new; }
    /// They came from further than the next cell, so that everybody is at another distance now.
    [[nodiscard]] bool has_jumped(const PlayerSession& session) const { return placed_[session.slot()].has_jumped; }

    /// Null when they are gone.
    [[nodiscard]] const PlayerSession* find(std::size_t slot, PlayerId player) const {
        const auto* session = slot < placed_.size() ? placed_[slot].session : nullptr;
        return session != nullptr && session->player() == player ? session : nullptr;
    }
    [[nodiscard]] const InterestCell& cell_of(const PlayerSession& session) const {
        return placed_[session.slot()].cell;
    }
    /// Whether around() of the one cell finds people in the other.
    [[nodiscard]] bool is_around(const InterestCell& centre, const InterestCell& other) const {
        return other.rings_to(centre) <= rings_;
    }

private:
    struct Placed {
        /// The number of the session, as another one may lie at the same address later.
        PlayerId player{};
        InterestCell cell{};
        const PlayerSession* session = nullptr;
        bool is_new = false;
        bool has_jumped = false;
    };

    void sort(const SessionTable& sessions);
    /// Calls `visit` with each group around a cell.
    template <typename Visit>
    void visit_around(const InterestCell& centre, std::int64_t rings, Visit&& visit) const {
        for_each_around(
            centre, rings, groups_.end(),
            [&](const InterestCell& cell) { return std::ranges::lower_bound(groups_, cell, {}, &Group::cell); },
            [](const auto& group) { return group->cell; }, visit);
    }

    std::int64_t rings_;
    /// By slot.
    std::vector<Placed> placed_;
    std::vector<const PlayerSession*> arrivals_;
    std::vector<const PlayerSession*> members_;
    std::vector<Group> groups_;
};

}  // namespace vw::server
