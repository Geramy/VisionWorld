#pragma once

#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>

#include <optional>

namespace vw::client {

/// Finds the thing that someone looks at.
class ThingSight {
public:
    struct Hit {
        CityThing thing;
        /// Along the look.
        float metres = 0.0F;
    };

    /// The look is in `scene`. Things that the server does not
    /// know yet are left out, as nobody can do anything with them.
    [[nodiscard]] static std::optional<Hit> nearest(const Sightline& look,
                                                    const Scene& scene,
                                                    const ThingsMoment& things, float within);
};

}  // namespace vw::client
