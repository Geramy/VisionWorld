#include <VWClientCore/Land/FarSight.hpp>

#include <VWShared/Globe/PiecesAround.hpp>

namespace vw::client {

std::vector<globe::PieceId> FarSight::tiles_around(const wire::WorldPosition& here) {
    auto tiles = tiles_within(kFarMetres, here, OverviewTile::kFar);
    const auto near = tiles_within(kNearMetres, here, OverviewTile::kNear);
    tiles.insert(tiles.end(), near.begin(), near.end());
    return tiles;
}

std::vector<globe::PieceId> FarSight::tiles_within(float metres, const wire::WorldPosition& middle,
                                                   std::uint8_t level) {
    std::vector<globe::PieceId> tiles;
    for (const auto& near : globe::PiecesAround::within(double{metres}, place_of(middle), level)) {
        tiles.push_back(near.piece);
    }
    return tiles;
}

}  // namespace vw::client
