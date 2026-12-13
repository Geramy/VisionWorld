#include <VWClientCore/Map/TileBounds.hpp>

#include <algorithm>

namespace vw::client {

std::optional<TileBounds> TileBounds::of(const land::TileSet& tiles) {
    std::optional<TileBounds> bounds;
    tiles.for_each([&](const land::Tile& tile) {
        const auto [low, high] = bounds.value_or(TileBounds{tile, tile});
        bounds = TileBounds{{std::min(low.x, tile.x), std::min(low.z, tile.z)},
                            {std::max(high.x, tile.x), std::max(high.z, tile.z)}};
    });
    return bounds;
}

}  // namespace vw::client
