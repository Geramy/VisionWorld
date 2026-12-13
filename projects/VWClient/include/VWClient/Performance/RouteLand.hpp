#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>
#include <VWClientCore/World/Scene.hpp>

namespace vw::client {

/// The route's hills in the form in which the server sends land. A real server would change
/// them when its generator changes, and times could not be compared any more.
class RouteLand {
public:
    /// Where the sea lies on the built-in land, in the metres of its heights. The server counts its
    /// heights from the sea, so all its land on the route is that much higher.
    static constexpr float kLiftMetres = -PreviewTerrain::kSeaLevel;

    /// Begins in the middle of the route.
    [[nodiscard]] static Scene scene();

    /// Patches of about 128 m with a height for every metre.
    [[nodiscard]] static WorldGround make(id<MTLDevice> device);

    /// Any other land in that form, without rivers.
    [[nodiscard]] static std::shared_ptr<const DrawnLand> drawn(id<MTLDevice> device, LandSnapshot land);

    /// The same as make(), and behind it land as far as 11 km, with mountains up to 350 m high from
    /// 1 km on.
    [[nodiscard]] static WorldGround make_with_far_land(id<MTLDevice> device);
};

}  // namespace vw::client
