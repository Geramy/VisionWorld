#include <VWClient/Things/PlacedThings.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <limits>

namespace vw::client {
namespace {

/// Screens show each colour as about the square of its number.
simd_float3 linear(std::uint32_t color) {
    const simd_float3 shown{static_cast<float>(color >> 16U & 0xFFU), static_cast<float>(color >> 8U & 0xFFU),
                            static_cast<float>(color & 0xFFU)};
    return shown * shown / (255.0F * 255.0F);
}

bool is_same(const wire::WorldPosition& a, const wire::WorldPosition& b) {
    return a.sector_x() == b.sector_x() && a.sector_z() == b.sector_z() && a.local().x() == b.local().x() &&
           a.local().y() == b.local().y() && a.local().z() == b.local().z();
}

}  // namespace

void PlacedThings::update(const ThingsMoment& things, const wire::WorldPosition& origin, simd_float3 eye,
                          const ViewBounds& bounds) {
    follow(things.squares, origin);
    for (auto& list : by_mesh_) {
        list.clear();
    }
    for (const auto& [key, square] : squares_) {
        if (!bounds.may_see(square.low, square.high)) {
            continue;
        }
        for (std::size_t i = 0; i < square.placed.size(); ++i) {
            const auto& thing = (*square.things)[i];
            if (!std::ranges::binary_search(things.hidden, thing.id)) {
                show(square.placed[i], thing.form.shape, eye);
            }
        }
    }
    for (const auto& [city, thing] : things.own) {
        show(placed(city, thing, origin), thing.form.shape, eye);
    }
}

void PlacedThings::follow(const KnownThings::Squares& squares, const wire::WorldPosition& origin) {
    if (!is_same(origin, origin_)) {
        origin_ = origin;
        squares_.clear();
    }
    std::erase_if(squares_, [&](const auto& entry) { return !squares.contains(entry.first); });
    for (const auto& [key, things] : squares) {
        auto& square = squares_[key];
        if (square.things != things) {
            square = make_square(key.city, things, origin);
        }
    }
}

PlacedThings::Square PlacedThings::make_square(const land::CityPlace& city, const KnownThings::Things& things,
                                               const wire::WorldPosition& origin) {
    constexpr auto kFar = std::numeric_limits<float>::max();
    Square square{.things = things, .placed = {}, .low = simd_float3(kFar), .high = simd_float3(-kFar)};
    square.placed.reserve(things->size());
    for (const auto& thing : *things) {
        const auto& added = square.placed.emplace_back(placed(city, thing, origin));
        const auto reach = simd_float3(simd_length(added.size) / 2);
        square.low = simd_min(square.low, added.place - reach);
        square.high = simd_max(square.high, added.place + reach);
    }
    return square;
}

VWThing PlacedThings::placed(const land::CityPlace& city, const things::Thing& thing,
                             const wire::WorldPosition& origin) {
    const auto place = offset_between(origin, things::CityFrame{city}.world(thing.pose.place));
    const auto size = thing.form.size.metres();
    const auto turn = thing.pose.turn.rotation();
    return {.place = {place.x(), place.y(), place.z()},
            .size = {size.x, size.y, size.z},
            .turn = {turn.x, turn.y, turn.z, turn.w},
            .color = linear(thing.form.color),
            .material = static_cast<unsigned int>(thing.form.material)};
}

void PlacedThings::show(const VWThing& thing, things::Shape shape, simd_float3 eye) {
    const auto metres = simd_distance(thing.place, eye);
    if (simd_reduce_max(thing.size) >= metres * kSmallestShare) {
        by_mesh_[ThingMeshes::number_of(shape, metres)].push_back(thing);
    }
}

}  // namespace vw::client
