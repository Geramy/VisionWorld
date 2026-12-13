#include <VWClientCore/Land/LandScene.hpp>

namespace vw::client {

PieceShape LandScene::shape_of(const globe::PieceId& piece) const {
    return PieceShape::on_planet(piece, scene_.frame());
}

}  // namespace vw::client
