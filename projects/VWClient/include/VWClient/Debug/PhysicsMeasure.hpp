#pragma once

namespace vw::client {

/// Development builds only, with -MeasurePhysics YES: writes into startup.log how long the
/// physics near a player takes on this device, while the world is shown as usual.
class PhysicsMeasure {
public:
    static void start_if_wanted();
};

}  // namespace vw::client
