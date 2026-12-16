#pragma once

#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <string>

namespace vw::client {

/// Finds the thing that someone looks at.
class ThingSight {
public:
    struct Hit {
        CityThing thing;
        /// Along the look.
        float metres = 0.0F;
        /// 1-based named mesh part / vertex group ID (0 if whole object / unnamed).
        std::uint32_t part_id = 0;
        std::string part_name{};
    };

    /// The look is in `scene`. When `meshes` is supplied, imported models are raycast against
    /// their actual triangle mesh BVH instead of their outer bounding box.
    [[nodiscard]] static std::optional<Hit> nearest(
        const Sightline& look, const Scene& scene, const ThingsMoment& things, float within,
        std::span<const ShownThing> loose = {}, const loose::ModelMeshBank* meshes = nullptr);
};

}  // namespace vw::client
