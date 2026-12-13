#pragma once

#include <VWBot/Town/TownPiece.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::bot {

/// What is left to do, so that exactly what is planned stands there.
struct TownChanges {
    /// Each standing thing counts for one piece, so what stands twice has to go once.
    [[nodiscard]] static TownChanges between(const TownPieces& planned, std::span<const things::Thing> standing);

    TownPieces missing;
    std::vector<ThingId> extra;
    /// These stay as they are.
    std::size_t right = 0;
};

}  // namespace vw::bot
