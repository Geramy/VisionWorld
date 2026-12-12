#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/Action.hpp>
#include <VWShared/Land/Term.hpp>

namespace vw::land {

/// Someone wants to do something somewhere.
struct Request {
    PersonId person{};
    Action action = Action::Enter;
    /// For terraforming, its height is the one that the land is to get.
    wire::WorldPosition where;
    float above_ground_metres = 0.0F;
    Time now;
};

}  // namespace vw::land
