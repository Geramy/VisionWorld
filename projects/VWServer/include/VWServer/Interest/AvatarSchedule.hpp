#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWServer/Interest/InterestGrid.hpp>
#include <VWServer/Interest/Stillness.hpp>
#include <VWServer/Interest/Turns.hpp>
#include <VWServer/World/PlayerSession.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Decides whose avatar one player hears about in each tick. Near avatars go out
/// every tick and far ones less often. When there are too many, all wait longer,
/// but none longer than the packet promises. Whoever stands still goes out seldom as well.
///
/// How far somebody is gets looked at when it is their turn and not before.
class AvatarSchedule {
public:
    explicit AvatarSchedule(float view_distance_metres);

    /// False when the viewer's slot has gone to someone else.
    [[nodiscard]] bool belongs_to(const PlayerSession& viewer) const { return owner_ == viewer.player(); }
    /// `around` are all whom the viewer may see from their cell. With too many for one view
    /// only the nearest count, until the next call. Starts again for another viewer.
    void renew(const PlayerSession& viewer, std::span<const PlayerSession* const> around);
    [[nodiscard]] bool leaves_out_some() const { return !nearest_.empty(); }
    /// Somebody who has come to a cell around the viewer.
    void add(const PlayerSession& arrival) { turns_.add(arrival.slot(), arrival.player()); }
    /// Somebody who is suddenly at another distance.
    void hurry(const PlayerSession& jumper) { turns_.hurry(jumper.player()); }
    /// The viewer is, so that all others are.
    void start_again() { owner_ = {}; }

    /// The viewer first, then those due, at most `limit` in all.
    [[nodiscard]] std::vector<wire::AvatarState> choose(const PlayerSession& viewer, const InterestGrid& grid,
                                                        const Stillness& stillness, std::uint32_t tick,
                                                        std::size_t limit);

private:
    static constexpr std::size_t kPaces = 5;

    struct Near {
        float distance_squared;
        const PlayerSession* session;
    };

    [[nodiscard]] bool is_among_nearest(std::size_t slot) const {
        return nearest_.empty() || (slot < nearest_.size() && nearest_[slot]);
    }

    float view_distance_squared_;
    PlayerId owner_{};
    Turns<kPaces> turns_;
    /// By slot. Empty when there is room for all.
    std::vector<bool> nearest_;
};

}  // namespace vw::server
