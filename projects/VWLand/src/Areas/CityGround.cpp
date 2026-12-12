#include <VWLand/Areas/CityGround.hpp>

#include <algorithm>

namespace vw::land {

std::vector<const LandArea*> CityGround::between(const Tile& low, const Tile& high) const {
    if (!slots_) {
        return areas_;
    }
    std::vector<bool> seen(areas_.size());
    std::vector<const LandArea*> found;
    for (auto z = low.z; z <= high.z; ++z) {
        for (auto x = low.x; x <= high.x; ++x) {
            const auto slot = (*slots_)[Tile{.x = x, .z = z}.index()];
            if (!seen[slot]) {
                seen[slot] = true;
                found.push_back(areas_[slot]);
            }
        }
    }
    return found;
}

void CityGround::put(const LandArea* area) {
    const auto known = std::ranges::find(areas_, area->id, &LandArea::id);
    const auto slot = static_cast<Slot>(known - areas_.begin());
    if (known == areas_.end()) {
        areas_.push_back(area);
    } else {
        *known = area;
    }
    if (areas_.size() == 1) {
        return;
    }
    if (!slots_) {
        slots_ = std::make_unique<Slots>();
    }
    area->tiles.for_each([&](const Tile& tile) { (*slots_)[tile.index()] = slot; });
}

void CityGround::remove(AreaId area) {
    const auto found = std::ranges::find(areas_, area, &LandArea::id);
    if (found == areas_.end()) {
        return;
    }
    const auto freed = static_cast<Slot>(found - areas_.begin());
    const auto last = static_cast<Slot>(areas_.size() - 1);
    *found = areas_.back();
    areas_.pop_back();
    if (areas_.size() <= 1) {
        slots_.reset();
    } else if (freed != last) {
        std::ranges::replace(*slots_, last, freed);
    }
}

}  // namespace vw::land
