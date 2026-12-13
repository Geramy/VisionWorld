#pragma once

#include <VWSchemas/common/Thing_generated.h>
#include <VWShared/Packets/Objects/ModelList.hpp>
#include <VWShared/Things/Thing.hpp>

#include <optional>
#include <span>

namespace vw::packets {

/// Things as they travel in packets. Reading gives nothing for what cannot be. `models` are
/// those that travel with them.
struct ThingWire {
    struct Body {
        things::ThingForm form;
        things::ThingPose pose;
    };

    [[nodiscard]] static wire::ThingBody write(const things::ThingForm& form,
                                               const things::ThingPose& pose, ModelList& models);
    [[nodiscard]] static std::optional<Body> read(const wire::ThingBody& body,
                                                  std::span<const things::ModelForm> models);

    [[nodiscard]] static wire::Thing write(const things::Thing& thing, ModelList& models);
    [[nodiscard]] static std::optional<things::Thing> read(const wire::Thing& thing,
                                                           std::span<const things::ModelForm> models);
};

}  // namespace vw::packets
