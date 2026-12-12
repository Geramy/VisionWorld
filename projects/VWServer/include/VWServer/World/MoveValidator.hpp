#pragma once

#include <VWServer/World/PlayerSession.hpp>
#include <VWServer/World/WorldRules.hpp>

#include <chrono>

namespace vw::server {

/// Decides whether a player could really have made a move.
class MoveValidator {
public:
    explicit MoveValidator(const WorldRules& rules) : rules_(rules) {}

    [[nodiscard]] bool allows(const PlayerSession& session, const wire::Move& move,
                              TimePoint now) const;

private:
    /// Standing still does not save up distance for a long jump.
    static constexpr std::chrono::seconds kMaxCreditedTime{1};

    WorldRules rules_;
};

}  // namespace vw::server
