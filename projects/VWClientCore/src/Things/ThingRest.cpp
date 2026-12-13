#include <VWClientCore/Things/ThingRest.hpp>

#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/Footprint.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;
using things::Footprint;

/// What only touches does not lie on each other.
bool is_above(const Footprint& upper, const Footprint& lower) {
    constexpr float kTouch = 0.01F;
    return upper.low.x + kTouch < lower.high.x && lower.low.x + kTouch < upper.high.x &&
           upper.low.z + kTouch < lower.high.z && lower.low.z + kTouch < upper.high.z;
}

Footprint footprint_of(const things::Thing& thing) {
    return Footprint::of(thing.form, thing.pose);
}

}  // namespace

std::optional<float> ThingRest::below(const CityThing& thing) const {
    auto height = ground_below(thing);
    if (!height) {
        return std::nullopt;
    }
    const auto own = footprint_of(thing.thing);
    things_.for_each([&](const land::CityPlace& city, const things::Thing& other) {
        if (city != thing.city || other.id == thing.thing.id) {
            return;
        }
        const auto there = footprint_of(other);
        if (there.high.y <= own.low.y + kNearMetres && is_above(own, there)) {
            height = std::max(*height, there.high.y);
        }
    });
    return height;
}

bool ThingRest::holds(const CityThing& thing) const {
    const auto height = below(thing);
    return height && std::abs(footprint_of(thing.thing).low.y - *height) < kNearMetres;
}

things::Thing ThingRest::settled(const CityThing& thing) const {
    auto after = thing.thing;
    if (const auto height = below(thing)) {
        const auto down = footprint_of(after).low.y - *height;
        after.pose.place.y -= things::ThingPlace::at({0.0F, down, 0.0F}).y;
    }
    return after;
}

/// On a slope it goes into the ground on the upper side, so that no corner hangs in the air,
/// but never with more than half of it.
std::optional<float> ThingRest::ground_below(const CityThing& thing) const {
    if (!ground_) {
        return std::nullopt;
    }
    const auto own = footprint_of(thing.thing);
    const things::CityFrame city{thing.city};
    // The city is flat and the planet is not, so the same height is lower at its sides.
    const auto at = [&](float x, float z) -> std::optional<float> {
        const auto place = city.world(Vector3{x, own.low.y, z});
        const auto height = ground_(place);
        return height ? std::optional{city.local(at_height(place, *height)).y} : std::nullopt;
    };
    const auto middle = at((own.low.x + own.high.x) / 2, (own.low.z + own.high.z) / 2);
    if (!middle) {
        return std::nullopt;
    }
    auto lowest = *middle;
    for (const auto x : {own.low.x, own.high.x}) {
        for (const auto z : {own.low.z, own.high.z}) {
            lowest = std::min(lowest, at(x, z).value_or(lowest));
        }
    }
    return std::max(lowest, *middle - (own.high.y - own.low.y) / 2);
}

}  // namespace vw::client
