#pragma once

#include <VWServer/Travel/StandingPlace.hpp>
#include <VWServer/World/PlayerSession.hpp>

#include <functional>

namespace vw::server {

/// What one traveller may do.
struct TravelPermits {
    using MayVisit = std::function<bool(const PlayerSession&)>;

    StandingPlace::MayEnter may_enter;
    /// Whether they may go to someone however far away that person is.
    MayVisit may_visit;
};

}  // namespace vw::server
