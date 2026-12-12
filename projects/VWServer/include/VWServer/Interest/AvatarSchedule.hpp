#pragma once

#include <VWServer/World/PlayerSession.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Decides whose avatar one player hears about in each tick. Near avatars go out
/// every tick and far ones less often. When there are too many, all wait longer,
/// but none longer than the packet promises.
class AvatarSchedule {
public:
    explicit AvatarSchedule(float view_distance_metres) : view_distance_(view_distance_metres) {}

    /// The viewer first, then those due, at most `limit` in all.
    [[nodiscard]] std::vector<wire::AvatarState> choose(
        const PlayerSession& viewer, std::span<const PlayerSession* const> around,
        std::uint32_t tick, std::size_t limit);

private:
    struct Candidate {
        float distance_squared;
        float urgency;
        const PlayerSession* session;
    };

    /// Starts again when the viewer's slot has gone to someone else.
    void remember_owner(const PlayerSession& viewer);
    [[nodiscard]] std::uint32_t ticks_since_sent(const PlayerSession& session, std::uint32_t tick);
    void find_in_view(const PlayerSession& viewer, std::span<const PlayerSession* const> around);
    void keep_those_due(std::uint32_t tick, std::size_t limit);

    float view_distance_;
    PlayerId owner_{};
    /// By the slot of the other player. 0 means never.
    std::vector<std::uint32_t> last_sent_;
    std::vector<Candidate> candidates_;
};

}  // namespace vw::server
