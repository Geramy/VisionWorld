#include <VWShared/Avatar/BodyProportions.hpp>

namespace vw::avatar {

BodyProportions::BodyProportions(const AvatarLook& look) {
    lengths_.fill(1.0F);
    for (const auto& change : Skeleton::kSliderLengths) {
        const auto amount = look.slider(change.slider);
        const auto factor = amount < 0.0F ? 1.0F - amount * (change.at_minus_one - 1.0F)
                                          : 1.0F + amount * (change.at_one - 1.0F);
        lengths_[static_cast<std::size_t>(change.length)] *= factor;
    }

    for (std::size_t index = 0; index < positions_.size(); ++index) {
        const auto& bone = Skeleton::kBones[Skeleton::kBones.id_at(index)];
        if (bone.parent) {
            const auto standard = bone.position - Skeleton::kBones[*bone.parent].position;
            positions_[index] =
                position(*bone.parent) + standard * (bone.length ? length(*bone.length) : 1.0F);
        }
    }

    // So far measured from the hips. Now the feet go on the ground.
    const auto ankle = Skeleton::kBones[Bone::LeftFoot].position.y * length(BoneLength::Foot);
    const auto up = ankle - position(Bone::LeftFoot).y;
    for (auto& bone : positions_) {
        bone.y += up;
    }
}

Vector3 BodyProportions::position(BodyPoint point) const {
    const auto& record = Skeleton::kPoints[point];
    const auto standard = record.position - Skeleton::kBones[record.parent].position;
    return position(record.parent) + standard * length(record.scales_with);
}

}  // namespace vw::avatar
