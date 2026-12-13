#include <VWLand/Things/ThingBook.hpp>

#include <algorithm>

namespace vw::land {

const ThingBook::Cells& ThingBook::cells_of(AreaId city) const {
    static const Cells kNone;
    const auto found = cells_.find(city);
    return found == cells_.end() ? kNone : found->second;
}

const ThingBook::Cell& ThingBook::cell_at(AreaId city, const ThingCell& cell) const {
    static const Cell kEmpty;
    const auto& cells = cells_of(city);
    const auto found = cells.find(cell.index());
    return found == cells.end() ? kEmpty : found->second;
}

void ThingBook::apply(const Changes<PlacedThing>& changes) {
    for (const auto& placed : changes.put) {
        strike(placed.key());
        enter(placed);
    }
    for (const auto id : changes.gone) {
        strike(id);
    }
}

void ThingBook::enter(const PlacedThing& placed) {
    things_.put(placed);
    auto& cell = cells_[placed.city][ThingCell::containing(placed.tile()).index()];
    cell.things.push_back(placed.key());
    cell.triangles += placed.thing.form.triangles();
    cell.reach_metres = std::max(cell.reach_metres, placed.thing.form.reach_metres());
}

void ThingBook::strike(ThingId id) {
    const auto* placed = things_.find(id);
    if (placed == nullptr) {
        return;
    }
    const auto city = cells_.find(placed->city);
    const auto found = city->second.find(ThingCell::containing(placed->tile()).index());
    auto& cell = found->second;
    cell.triangles -= placed->thing.form.triangles();
    *std::ranges::find(cell.things, id) = cell.things.back();
    cell.things.pop_back();
    if (placed->thing.form.reach_metres() >= cell.reach_metres) {
        cell.reach_metres = 0.0F;
        for (const auto other : cell.things) {
            cell.reach_metres =
                std::max(cell.reach_metres, things_.find(other)->thing.form.reach_metres());
        }
    }
    if (cell.things.empty()) {
        city->second.erase(found);
    }
    if (city->second.empty()) {
        cells_.erase(city);
    }
    things_.remove(id);
}

}  // namespace vw::land
