#pragma once

#include <VWShared/Land/TileSet.hpp>

#include <optional>

namespace vw::client {

/// The smallest rectangle around some tiles of a city.
struct TileBounds {
    [[nodiscard]] bool operator==(const TileBounds&) const = default;

    /// Empty when there are none.
    [[nodiscard]] static std::optional<TileBounds> of(const land::TileSet& tiles);

    land::Tile lowest;
    /// Still inside.
    land::Tile highest;
};

}  // namespace vw::client
