#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>

namespace vw::client {

/// Makes a body longer or shorter, bone by bone, by the lengths that the sliders ask for.
/// A thigh only gets longer, a hand grows as a whole, and a tall person grows evenly.
class Growth {
public:
    Growth(const BodyShape& shape, const avatar::AvatarLook& look);

    [[nodiscard]] bool changes_anything() const { return changes_; }
    /// Where a point goes that only hangs on this bone, or on this helper: they count on
    /// after the bones.
    [[nodiscard]] avatar::Vector3 moved(std::size_t bone, const avatar::Vector3& point) const {
        const auto& part = parts_[bone];
        const auto step = point - part.from;
        return part.to + (step + part.along * (body::dot(step, part.along) * part.longer)) * part.larger;
    }
    /// How many times larger a bone is on all sides.
    [[nodiscard]] float larger(avatar::Bone bone) const { return parts_[static_cast<std::size_t>(bone)].larger; }
    /// Not on the ground yet.
    [[nodiscard]] BodyShape shape() const;

private:
    struct Part {
        avatar::Vector3 from;
        avatar::Vector3 to;
        /// A direction, and how much longer than before in it.
        avatar::Vector3 along{0.0F, 1.0F, 0.0F};
        float longer = 0.0F;
        float larger = 1.0F;
    };

    std::array<Part, avatar::Skeleton::kDrawnBones> parts_;
    bool changes_ = false;
};

}  // namespace vw::client
