#pragma once

#include <VWLand/Areas/LandArea.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace vw::land {

/// Which area each tile of one city belongs to. An undivided city needs no table.
class CityGround {
public:
    [[nodiscard]] const LandArea* at(const Tile& tile) const {
        return areas_[slots_ ? (*slots_)[tile.index()] : 0];
    }

    /// The areas with a tile from `low` to `high`, each once.
    [[nodiscard]] std::vector<const LandArea*> between(const Tile& low, const Tile& high) const;

    [[nodiscard]] const std::vector<const LandArea*>& areas() const { return areas_; }

    /// Adds an area or takes its new shape. `area` must live as long as it is here.
    void put(const LandArea* area);
    void remove(AreaId area);

private:
    /// A city holds at most 1024 parcels of the least size.
    using Slot = std::uint16_t;
    using Slots = std::array<Slot, Tile::kPerCity>;

    std::vector<const LandArea*> areas_;
    std::unique_ptr<Slots> slots_;
};

}  // namespace vw::land
