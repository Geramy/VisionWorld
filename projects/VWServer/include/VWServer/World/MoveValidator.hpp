#pragma once

#include <VWServer/World/PlayerSession.hpp>
#include <VWServer/World/WorldRules.hpp>

#include <optional>

namespace vw::server {

/// Decides whether a player could really have made a move, and on land that this server runs.
class MoveValidator {
public:
    explicit MoveValidator(const WorldRules& rules) : rules_(rules) {}

    /// What is left of the player's travel budget after the move, in metres. Empty when
    /// they could not have made it.
    [[nodiscard]] std::optional<float> budget_after(const PlayerSession& session,
                                                    const wire::Move& move, TimePoint now) const;

private:
    /// Standing still saves up no more than this much travel.
    static constexpr float kMaxSavedSeconds = 1.0F;

    WorldRules rules_;
};

}  // namespace vw::server
