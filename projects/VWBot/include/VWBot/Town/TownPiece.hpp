#pragma once

#include <VWShared/Things/Thing.hpp>

#include <vector>

namespace vw::bot {

/// One thing of the town, before anybody has put it there.
struct TownPiece {
    things::ThingForm form{};
    things::ThingPose pose{};
};

using TownPieces = std::vector<TownPiece>;

}  // namespace vw::bot
