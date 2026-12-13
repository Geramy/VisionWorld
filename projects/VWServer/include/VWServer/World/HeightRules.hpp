#pragma once

#include <VWServer/World/Footing.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <optional>

namespace vw::server {

/// Decides how high a player can be. They may jump and fall, but not fly: whoever left
/// the ground stays below the arc of one jump until they stand again.
class HeightRules {
public:
    /// How far off the ground still counts as standing, for a life-size avatar.
    static constexpr float kSlackMetres = 0.5F;
    /// Moves come late or get lost, so the server may notice a jump after it began, or
    /// the landing after it happened.
    static constexpr std::chrono::milliseconds kLateness{300};

    /// The player's footing after a move to `height`, where their feet are at `ground` when
    /// they stand or swim. Empty when they cannot be there. They last moved at `moved_at`.
    [[nodiscard]] static std::optional<Footing> after(const Footing& before, TimePoint moved_at,
                                                      float height, float ground, float scale,
                                                      TimePoint now);

    /// The same for a move to where their feet are at `ground`. Keeps the new footing. Always true
    /// where nobody knows the land yet.
    [[nodiscard]] static bool allow(PlayerSession& session, const wire::Move& move,
                                    std::optional<float> ground, TimePoint now);
};

}  // namespace vw::server
