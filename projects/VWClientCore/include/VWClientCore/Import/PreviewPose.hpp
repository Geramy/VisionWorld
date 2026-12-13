#pragma once

#include <VWClientCore/Import/PreviewFacts.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// How something that is not imported yet stands in the world.
struct PreviewPose {
    /// Where the middle of its underside is.
    wire::WorldPosition place{};
    /// In the scene, as all directions here.
    float yaw = 0.0F;
    /// Metres for each unit of the file.
    float scale = 1.0F;
    /// The file has z up, as many tools do, so it is stood upright.
    bool is_tipped = false;

    /// How wide, high and deep it is now, in metres, before it is turned.
    [[nodiscard]] avatar::Vector3 size(const PreviewFacts& facts) const;
    /// Where a point of the file is, in metres from `place`.
    [[nodiscard]] avatar::Vector3 from_file(const PreviewFacts& facts,
                                            const avatar::Vector3& point) const;

    /// How far along a ray it is met, in lengths of `along`. Negative when it is not. Both are
    /// in metres from `place`. `margin` makes it larger on each side.
    [[nodiscard]] float meets(const PreviewFacts& facts, const avatar::Vector3& from,
                              const avatar::Vector3& along, float margin) const;
};

}  // namespace vw::client
