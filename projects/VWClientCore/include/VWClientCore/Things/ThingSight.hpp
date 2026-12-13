#pragma once

#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>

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

    /// `origin` is the place that the look is measured from. Things that the server does not
    /// know yet are left out, as nobody can do anything with them.
    [[nodiscard]] static std::optional<Hit> nearest(const Sightline& look,
                                                    const wire::WorldPosition& origin,
                                                    const ThingsMoment& things, float within);
};

}  // namespace vw::client
