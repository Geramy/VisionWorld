#pragma once

#include <VWServer/World/Footing.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <optional>

namespace vw::server {

/// Bounds each flight from the ground, including one requested extra arc.
class HeightRules {
public:
    /// How far off the ground still counts as standing, for a life-size avatar.
    static constexpr float kSlackMetres = 0.5F;
    /// Moves come late or get lost, so the server may notice a jump after it began, or
    /// the landing after it happened.
    static constexpr std::chrono::milliseconds kLateness{300};

    struct ExtraJump {
        float previous_height;
        std::chrono::milliseconds first_arc;
        std::chrono::milliseconds age;
    };

    /// The player's footing after a move to `height`, where their feet are at `ground` when
    /// they stand or swim. Empty when they cannot be there. They last moved at `moved_at`.
    [[nodiscard]] static std::optional<Footing> after(const Footing& before, TimePoint moved_at,
                                                      float height, float ground, float scale,
                                                      TimePoint now,
                                                      std::optional<ExtraJump> extra = std::nullopt);

    /// Unknown land leaves ordinary footing alone and cannot authorize an extra arc.
    [[nodiscard]] static std::optional<Footing> after(
        const PlayerSession& session, const wire::Move& move, std::optional<float> ground,
        TimePoint now, std::uint16_t first_arc, std::optional<std::uint16_t> extra_age);
};

}  // namespace vw::server
