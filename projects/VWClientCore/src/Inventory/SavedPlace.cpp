#include <VWClientCore/Inventory/SavedPlace.hpp>

#include <VWSchemas/inventory/PlaceMark_generated.h>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>

#include <cmath>
#include <cstdint>
#include <numbers>

namespace vw::client {
namespace {

/// A place mark of the flat world: a square of 1024 m, and metres in it.
struct FlatMark {
    std::int32_t column;
    std::int32_t row;
    float x;
    float y;
    float z;
    float yaw;
};
static_assert(sizeof(FlatMark) == 24 && sizeof(FlatMark) != sizeof(wire::PlaceMark));

/// Where 0014_cities_on_the_planet.sql put the squares.
land::CityGrid squares() {
    constexpr auto kDegree = std::numbers::pi / 180.0;
    constexpr auto kNorth = 27.0539 * kDegree;
    constexpr auto kEast = -40.103 * kDegree;
    const globe::Vector up{std::cos(kNorth) * std::sin(kEast), std::sin(kNorth), std::cos(kNorth) * std::cos(kEast)};
    return land::CityGrid{land::CityPlace::facing_north(position_of(globe::Place::above(up, 0.0)))};
}

}  // namespace

std::optional<wire::WorldPosition> SavedPlace::in(ByteView content) {
    if (const auto mark = packets::StructPayload<wire::PlaceMark>::read_exact(content)) {
        return mark->position();
    }
    // Further away than any city was, the squares lie too crooked on the ball.
    constexpr std::int32_t kFurthest = 1'000;
    const auto mark = packets::StructPayload<FlatMark>::read_exact(content);
    if (!mark || std::abs(mark->column) > kFurthest || std::abs(mark->row) > kFurthest ||
        !std::isfinite(mark->x + mark->y + mark->z)) {
        return std::nullopt;
    }
    return squares().place(mark->column, mark->row, {mark->x, mark->y, mark->z});
}

}  // namespace vw::client
