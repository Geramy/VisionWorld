#pragma once

#include <VWSchemas/common/Thing_generated.h>
#include <VWShared/Things/Thing.hpp>

#include <optional>

namespace vw::packets {

/// Things as they travel in packets. Reading gives nothing for what cannot be.
struct ThingWire {
    struct Body {
        things::ThingForm form;
        things::ThingPose pose;
    };

    [[nodiscard]] static wire::ThingBody write(const things::ThingForm& form,
                                               const things::ThingPose& pose);
    [[nodiscard]] static std::optional<Body> read(const wire::ThingBody& body);

    [[nodiscard]] static wire::Thing write(const things::Thing& thing);
    [[nodiscard]] static std::optional<things::Thing> read(const wire::Thing& thing);
};

}  // namespace vw::packets
