#pragma once

#include <VWLand/Core/KeyHash.hpp>
#include <VWLand/Core/Shelf.hpp>
#include <VWLand/Things/PlacedThing.hpp>
#include <VWLand/Things/ThingCell.hpp>

#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>

namespace vw::land {

/// All things that stand on land, and where to find them.
class ThingBook {
public:
    struct Cell {
        std::vector<ThingId> things;
        std::uint32_t triangles = 0;
        /// None of them reaches further from its middle.
        float reach_metres = 0.0F;
    };
    /// By the index of the cell. Those without things are missing.
    using Cells = std::map<std::size_t, Cell>;

    [[nodiscard]] const Shelf<PlacedThing>& things() const { return things_; }
    /// Empty for a city without things.
    [[nodiscard]] const Cells& cells_of(AreaId city) const;
    [[nodiscard]] const Cell& cell_at(AreaId city, const ThingCell& cell) const;

    void apply(const Changes<PlacedThing>& changes);

private:
    void enter(const PlacedThing& placed);
    void strike(ThingId id);

    Shelf<PlacedThing> things_;
    std::unordered_map<AreaId, Cells, KeyHash> cells_;
};

}  // namespace vw::land
