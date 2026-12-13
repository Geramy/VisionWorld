#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <optional>

namespace vw::server {

/// Where somebody stands who may be on top of something that was built, or under water.
class ThingFooting {
public:
    /// `feet` is where they say they are. Empty where nobody knows the land yet. Somewhere in
    /// the box around a thing counts as on it, as there may be a slope, and so does close
    /// beside it, as moves come late.
    [[nodiscard]] static std::optional<float> at(const land::LandBooks& books,
                                                 const wire::WorldPosition& feet,
                                                 const LandStore& ground);

private:
    static constexpr float kBesideMetres = 0.5F;
    /// Nobody needs to look for a thing to stand so little above the land.
    static constexpr float kOnLandMetres = 0.02F;
};

}  // namespace vw::server
