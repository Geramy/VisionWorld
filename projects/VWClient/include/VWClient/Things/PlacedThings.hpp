#pragma once

#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Things/ThingMeshes.hpp>
#include <VWClient/Things/ThingShaderTypes.h>
#include <VWClientCore/Things/ThingsMoment.hpp>

#include <array>
#include <map>
#include <span>
#include <vector>

namespace vw::client {

/// Where the things around the player are drawn. What has not changed since the last frame
/// is not worked out again.
class PlacedThings {
public:
    /// Finds out what is to be drawn. `origin` is where all places are measured from.
    void update(const ThingsMoment& things, const wire::WorldPosition& origin, simd_float3 eye,
                const ViewBounds& bounds);

    /// Those with the mesh of that number.
    [[nodiscard]] std::span<const VWThing> with_mesh(std::size_t number) const {
        return by_mesh_[number];
    }

private:
    /// What would be smaller than this share of its distance is left out, which is about a
    /// pixel and a half.
    static constexpr float kSmallestShare = 0.001F;

    struct Square {
        /// What it was made from.
        KnownThings::Things things;
        /// In the same order.
        std::vector<VWThing> placed;
        simd_float3 low;
        simd_float3 high;
    };

    [[nodiscard]] static VWThing placed(const land::CityPlace& city, const things::Thing& thing,
                                        const wire::WorldPosition& origin);
    [[nodiscard]] static Square make_square(const land::CityPlace& city,
                                            const KnownThings::Things& things,
                                            const wire::WorldPosition& origin);
    void follow(const KnownThings::Squares& squares, const wire::WorldPosition& origin);
    void show(const VWThing& thing, things::Shape shape, simd_float3 eye);

    wire::WorldPosition origin_;
    std::map<things::ThingSquare, Square> squares_;
    std::array<std::vector<VWThing>, ThingMeshes::kCount> by_mesh_;
};

}  // namespace vw::client
