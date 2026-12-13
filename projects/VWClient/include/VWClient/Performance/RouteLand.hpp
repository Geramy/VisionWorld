#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClientCore/World/Scene.hpp>

namespace vw::client {

/// The route's hills in the form in which the server sends land. A real server would change
/// them when its generator changes, and times could not be compared any more.
class RouteLand {
public:
    /// Begins in the middle of the route.
    [[nodiscard]] static Scene scene();

    /// Patches of about 128 m with a height for every metre.
    [[nodiscard]] static WorldGround make(id<MTLDevice> device);

    /// The same, and behind it land as far as 11 km, with mountains up to 350 m high from
    /// 1 km on.
    [[nodiscard]] static WorldGround make_with_far_land(id<MTLDevice> device);
};

}  // namespace vw::client
