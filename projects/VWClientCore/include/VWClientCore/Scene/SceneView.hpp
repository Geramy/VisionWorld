#pragma once

#include <VWClientCore/Scene/CellSight.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <span>

namespace vw::client {

/// From where the world is seen, and how much of it.
class SceneView {
public:
    /// Four columns one after the other, as in simd_float4x4.
    using Matrix = std::array<float, 16>;

    /// `origin` is where places in the scene are measured from, and `viewer` is in the middle
    /// between the eyes. `eyes` are the projections from the scene, one or two of them.
    /// `pixels` is how many of them a metre covers that is one metre away, in the middle of
    /// the view, where the picture is finest.
    SceneView(const wire::WorldPosition& origin, const avatar::Vector3& viewer,
              std::span<const Matrix> eyes, float pixels);

    [[nodiscard]] CellSight from(const wire::WorldPosition& corner) const;

private:
    wire::WorldPosition origin_;
    CellSight scene_;
};

}  // namespace vw::client
