#include <VWShared/Terrain/LandSight.hpp>

#include <VWShared/Globe/PiecesAround.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

namespace vw {

std::vector<globe::PieceId> LandSight::around(const globe::PieceId& middle) {
    std::vector<globe::PieceId> pieces;
    for (const auto& near : globe::PiecesAround::within(kMetres, place_of(middle_of(middle)), middle.level)) {
        pieces.push_back(near.piece);
    }
    return pieces;
}

bool LandSight::keeps(const globe::PieceId& piece, const globe::PieceId& middle) {
    return globe::PiecesAround::metres_to(piece, place_of(middle_of(middle))) < kKeptMetres;
}

}  // namespace vw
