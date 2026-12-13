#include <VWShared/Things/CityFrame.hpp>

namespace vw::things {

CityFrame::Spot CityFrame::spot_under(const wire::WorldPosition& position) const {
    // Straight down is towards the middle of the planet, which lies under the city's middle.
    const auto metres = frame_.from(place_of(position));
    const auto share = globe::Ball::kRadiusMetres / (globe::Ball::kRadiusMetres + metres.y);
    return {metres.x * share + land::CityPlace::kHalfMetres, metres.z * share + land::CityPlace::kHalfMetres};
}

std::optional<land::Tile> CityFrame::tile_under(const wire::WorldPosition& position) const {
    constexpr auto kSide = static_cast<double>(land::CityPlace::kSizeMetres);
    if (frame_.from(place_of(position)).y < -0.5 * globe::Ball::kRadiusMetres) {
        return std::nullopt;
    }
    const auto [x, z] = spot_under(position);
    const auto is_inside = x >= 0.0 && x < kSide && z >= 0.0 && z < kSide;
    return is_inside ? std::optional{land::Tile{.x = static_cast<std::int32_t>(x) / land::Tile::kSizeMetres,
                                                .z = static_cast<std::int32_t>(z) / land::Tile::kSizeMetres}}
                     : std::nullopt;
}

}  // namespace vw::things
