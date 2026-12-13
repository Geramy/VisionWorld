#pragma once

#include <VWServer/World/PlayerSession.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Whom one player has been told about.
class PresenceView {
public:
    /// What to tell the player next. Those who left come first, then the longest here.
    struct Change {
        PlayerId player;
        /// Null for someone who is gone or far away.
        const PlayerSession* arrived;
        /// Only the look is news.
        bool was_known = false;
    };

    explicit PresenceView(float view_distance_metres) : view_distance_(view_distance_metres) {}

    /// At most `limit` changes, and all new looks, which the player is then taken to know.
    /// `by_slot` holds everyone in the world at their slot, and null where nobody is.
    [[nodiscard]] std::vector<Change> update(const PlayerSession& viewer,
                                             std::span<const PlayerSession* const> around,
                                             std::span<const PlayerSession* const> by_slot,
                                             std::size_t limit);

private:
    /// Walking along the edge of the view must not cause news all the time.
    static constexpr float kForgetBeyondViews = 1.5F;

    void forget_the_gone(const PlayerSession& viewer,
                         std::span<const PlayerSession* const> by_slot, std::size_t limit,
                         std::vector<Change>& changes);
    /// Of those who are known already.
    [[nodiscard]] std::vector<Change> new_looks(std::span<const PlayerSession* const> by_slot);
    void meet_the_near(const PlayerSession& viewer, std::span<const PlayerSession* const> around,
                       std::size_t limit, std::vector<Change>& changes);

    float view_distance_;
    PlayerId owner_{};
    /// By the slot of the other player.
    std::vector<PlayerId> known_;
    /// The highest number of a look that the player has seen.
    std::uint64_t known_look_ = 0;
};

}  // namespace vw::server
