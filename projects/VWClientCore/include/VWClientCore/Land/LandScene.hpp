#pragma once

#include <VWClientCore/Land/PieceShape.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>
#include <VWShared/Globe/PieceId.hpp>

namespace vw::client {

/// Where land lies in the scene around the player, which begins at some place in the world.
class LandScene {
public:
    explicit LandScene(const Scene& scene) : scene_(scene) {}

    /// Of near land as well as of a tile seen from afar.
    [[nodiscard]] PieceShape shape_of(const globe::PieceId& piece) const;

    [[nodiscard]] const Scene& scene() const { return scene_; }

private:
    Scene scene_;
};

}  // namespace vw::client
