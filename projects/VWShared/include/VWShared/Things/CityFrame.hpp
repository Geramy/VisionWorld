#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Tile.hpp>
#include <VWShared/Things/ThingPlace.hpp>

#include <optional>

namespace vw::things {

/// The only way from the flat frame of a city to the world and back. In it, x and z are
/// counted in metres from the corner of the city where they are lowest, and y from the level
/// of the sea under its middle.
class CityFrame {
public:
    explicit CityFrame(const land::CityPlace& city) : frame_(city.frame()) {}

    [[nodiscard]] wire::WorldPosition world(const ThingPlace& place) const { return world(place.metres()); }
    [[nodiscard]] wire::WorldPosition world(const avatar::Vector3& metres) const {
        return position_of(frame_.at({metres.x - land::CityPlace::kHalfMetres, metres.y,
                                      metres.z - land::CityPlace::kHalfMetres}));
    }
    /// On the ground, so many metres above height 0.
    [[nodiscard]] wire::WorldPosition on_ground(float x, float z, float height = 0.0F) const {
        return at_height(world(avatar::Vector3{x, 0.0F, z}), height);
    }

    /// Metres in the frame of the city, also for what lies outside it.
    [[nodiscard]] avatar::Vector3 local(const wire::WorldPosition& position) const {
        const auto metres = frame_.from(place_of(position));
        return {static_cast<float>(metres.x + land::CityPlace::kHalfMetres), static_cast<float>(metres.y),
                static_cast<float>(metres.z + land::CityPlace::kHalfMetres)};
    }

    /// A spot on the ground, however high the place above it is.
    struct Spot {
        double x = 0.0;
        double z = 0.0;
    };
    /// For a place on this side of the planet.
    [[nodiscard]] Spot spot_under(const wire::WorldPosition& position) const;
    /// The tile that a place lies above or below. Empty outside the city.
    [[nodiscard]] std::optional<land::Tile> tile_under(const wire::WorldPosition& position) const;

    [[nodiscard]] const globe::LocalFrame& axes() const { return frame_; }

private:
    globe::LocalFrame frame_;
};

}  // namespace vw::things
