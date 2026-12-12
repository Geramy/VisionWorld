#pragma once

#include <VWLand/Areas/LandOwner.hpp>
#include <VWLand/Areas/Offer.hpp>
#include <VWLand/Geometry/CityPlace.hpp>
#include <VWLand/Geometry/TileSet.hpp>

#include <optional>

namespace vw::land {

/// Land with one owner: a parcel, or what is left of a city after splitting parcels
/// from it. The areas of a city cover all of it and never overlap.
struct LandArea {
    using Key = AreaId;

    [[nodiscard]] AreaId key() const { return id; }
    [[nodiscard]] bool is_city() const { return id == city; }
    [[nodiscard]] bool is_owned_by(const LandOwner& someone) const { return owner == someone; }
    [[nodiscard]] bool operator==(const LandArea&) const = default;

    AreaId id{};
    AreaId city{};
    CityPlace place;
    /// Empty when the last owner is no more and nobody has taken over.
    std::optional<LandOwner> owner;
    TileSet tiles;
    /// Everyone may always walk here.
    bool is_road = false;
    std::optional<Offer> offer;
};

}  // namespace vw::land
