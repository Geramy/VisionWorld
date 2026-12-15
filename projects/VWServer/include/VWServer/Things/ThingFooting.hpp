#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <optional>

namespace vw::server {

/// Where somebody stands who may be on top of something that was built.
class ThingFooting {
public:
    /// `feet` is where they say they are. Empty where nobody knows the land yet. When `meshes`
    /// is provided, imported models compute footing from their actual triangle mesh floor.
    [[nodiscard]] static std::optional<float> at(const land::LandBooks& books,
                                                 const wire::WorldPosition& feet,
                                                 const LandStore& ground,
                                                 loose::ModelMeshBank* meshes = nullptr);

private:
    static constexpr float kBesideMetres = 0.5F;
    /// Nobody needs to look for a thing to stand so little above the land.
    static constexpr float kOnLandMetres = 0.02F;
};

}  // namespace vw::server
