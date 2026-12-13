#include <VWLand/Things/ThingRules.hpp>

#include <VWShared/Things/Footprint.hpp>

#include <algorithm>
#include <cmath>

namespace vw::land {
namespace {

PlacedThing placed_as(const ThingRules::Wish& wish) {
    return {.thing = {.form = wish.form, .pose = wish.pose}};
}

}  // namespace

std::optional<Refusal> ThingRules::objection_to(const Wish& wish, const City& city) const {
    return objection(wish, city, Action::Build, nullptr);
}

std::optional<Refusal> ThingRules::objection_to(const Wish& wish, const PlacedThing& placed) const {
    const auto& city = *land_.cities().find(placed.city);
    if (placed.thing.owner == wish.by) {
        return objection(wish, city, Action::Build, &placed);
    }
    if (wish.form != placed.thing.form) {
        return Refusal::NotYours;
    }
    const auto here = placed.tile();
    if (!may(wish.by, Action::MoveObjects, city, here, here, wish.now)) {
        return Refusal::NotAllowedHere;
    }
    return objection(wish, city, Action::MoveObjects, &placed);
}

std::optional<Refusal> ThingRules::objection_to_removal(PersonId by, const PlacedThing& placed,
                                                        Time now) const {
    const auto here = placed.tile();
    const auto& city = *land_.cities().find(placed.city);
    const auto is_allowed =
        placed.thing.owner == by || may(by, Action::Manage, city, here, here, now);
    return is_allowed ? std::nullopt : std::optional{Refusal::NotYours};
}

std::optional<Refusal> ThingRules::objection(const Wish& wish, const City& city, Action action,
                                             const PlacedThing* before) const {
    if (!wish.form.is_valid() || !wish.pose.is_valid() || !std::isfinite(wish.highest_metres)) {
        return Refusal::BadThing;
    }
    if (const auto* by = people_.people().find(wish.by); by != nullptr && by->has_hidden_things) {
        return Refusal::NotAllowedHere;
    }
    const auto footprint = things::Footprint::of(wish.form, wish.pose);
    if (!footprint.is_inside_city()) {
        return Refusal::OverTheEdge;
    }
    if (!may(wish.by, action, city, footprint.low_tile(), footprint.high_tile(), wish.now)) {
        return Refusal::NotAllowedHere;
    }
    if (wish.highest_metres > city.limits.highest_build_metres) {
        return Refusal::TooHigh;
    }
    return has_room(wish, city.id, before) ? std::nullopt : std::optional{Refusal::LandIsFull};
}

bool ThingRules::may(PersonId person, Action action, const City& city, const Tile& low,
                     const Tile& high, Time now) const {
    const auto areas = land_.ground_at(city.place)->between(low, high);
    return std::ranges::all_of(areas, [&](const LandArea* area) {
        return static_cast<bool>(permissions_.explain_on(*area, person, action, now));
    });
}

bool ThingRules::has_room(const Wish& wish, AreaId city, const PlacedThing* before) const {
    const auto cell = ThingCell::containing(placed_as(wish).tile());
    const auto& there = book_.cell_at(city, cell);
    const auto is_there_already =
        before != nullptr && ThingCell::containing(before->tile()) == cell;
    const auto own = is_there_already ? before->thing.form.triangles() : 0;
    // What fitted before fits again, also where the limit was lowered since.
    const auto is_more = wish.form.triangles() > own;
    return (is_there_already || there.things.size() < limits_.things) &&
           (!is_more || there.triangles - own + wish.form.triangles() <= limits_.triangles);
}

}  // namespace vw::land
