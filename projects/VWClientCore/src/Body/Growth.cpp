#include "Growth.hpp"

#include <VWShared/Avatar/BodyProportions.hpp>

#include <algorithm>
#include <optional>

namespace vw::client {

using namespace body;
using avatar::Bone;
using avatar::BoneLength;
using avatar::HelperBone;
using avatar::LookSlider;
using avatar::Skeleton;

namespace {

constexpr std::size_t index_of(Bone bone) { return static_cast<std::size_t>(bone); }
constexpr std::size_t index_of(HelperBone bone) { return Skeleton::kBones.size() + static_cast<std::size_t>(bone); }

/// A bone that only gets longer, towards the next one.
struct Limb {
    Bone bone;
    Bone next;
    BoneLength length;
};
constexpr std::array kLimbs{
    Limb{Bone::Spine, Bone::Chest, BoneLength::Torso},
    Limb{Bone::Chest, Bone::UpperChest, BoneLength::Torso},
    Limb{Bone::UpperChest, Bone::Neck, BoneLength::Torso},
    Limb{Bone::Neck, Bone::Head, BoneLength::Neck},
    Limb{Bone::LeftUpperArm, Bone::LeftLowerArm, BoneLength::UpperArm},
    Limb{Bone::LeftLowerArm, Bone::LeftHand, BoneLength::LowerArm},
    Limb{Bone::LeftLowerArmTwist, Bone::LeftHand, BoneLength::LowerArm},
    Limb{Bone::RightUpperArm, Bone::RightLowerArm, BoneLength::UpperArm},
    Limb{Bone::RightLowerArm, Bone::RightHand, BoneLength::LowerArm},
    Limb{Bone::RightLowerArmTwist, Bone::RightHand, BoneLength::LowerArm},
    Limb{Bone::LeftUpperLeg, Bone::LeftLowerLeg, BoneLength::UpperLeg},
    Limb{Bone::LeftLowerLeg, Bone::LeftFoot, BoneLength::LowerLeg},
    Limb{Bone::RightUpperLeg, Bone::RightLowerLeg, BoneLength::UpperLeg},
    Limb{Bone::RightLowerLeg, Bone::RightFoot, BoneLength::LowerLeg},
};

/// The length that makes a bone larger on all sides.
std::optional<BoneLength> size_of(Bone bone) {
    using enum avatar::BodyPart;
    const auto& record = Skeleton::kBones[bone];
    if (record.part == LeftHand || record.part == RightHand) {
        // The bones in the palm have no length of their own.
        return bone == Bone::LeftHand || bone == Bone::RightHand ? BoneLength::Palm
                                                                 : record.length.value_or(BoneLength::Palm);
    }
    switch (bone) {
        case Bone::Head:
        case Bone::LeftEye:
        case Bone::RightEye:
        case Bone::Jaw:
            return BoneLength::Head;
        case Bone::LeftFoot:
        case Bone::RightFoot:
        case Bone::LeftToes:
        case Bone::RightToes:
            return BoneLength::Foot;
        default:
            return std::nullopt;
    }
}

/// The length of the way from the parent to a bone.
std::optional<BoneLength> way_of(Bone bone) {
    if (const auto length = Skeleton::kBones[bone].length) {
        return length;
    }
    return bone == Bone::LeftLowerArmTwist || bone == Bone::RightLowerArmTwist ? BoneLength::LowerArm
                                                                               : size_of(bone);
}

}  // namespace

Growth::Growth(const BodyShape& shape, const avatar::AvatarLook& look) {
    // Height makes everything larger. The other sliders work on single bones.
    avatar::AvatarLook only_height;
    only_height.set_slider(LookSlider::Height, look.slider(LookSlider::Height));
    const auto taller = avatar::BodyProportions{only_height}.length(BoneLength::Torso);
    auto without_height = look;
    without_height.set_slider(LookSlider::Height, 0.0F);
    const avatar::BodyProportions lengths{without_height};
    const auto times = [&](std::optional<BoneLength> length) { return length ? lengths.length(*length) : 1.0F; };

    for (std::size_t index = 0; index < Skeleton::kBones.size(); ++index) {
        const auto bone = Skeleton::kBones.id_at(index);
        auto& part = parts_[index];
        part.from = part.to = shape.place(bone);
        part.larger = times(size_of(bone));
        if (const auto parent = Skeleton::kBones[bone].parent) {
            part.to = parts_[index_of(*parent)].to + shape.between(*parent, bone) * times(way_of(bone));
        }
        changes_ = changes_ || times(way_of(bone)) != 1.0F;
    }
    for (const auto& limb : kLimbs) {
        auto& part = parts_[index_of(limb.bone)];
        part.along = unit(shape.between(limb.bone, limb.next));
        part.longer = times(limb.length) - 1.0F;
    }
    const auto helper = [&](HelperBone front, HelperBone back, Bone left, Bone right) {
        auto between = parts_[index_of(left)];
        between.from = (between.from + parts_[index_of(right)].from) * 0.5F;
        between.to = (between.to + parts_[index_of(right)].to) * 0.5F;
        parts_[index_of(front)] = parts_[index_of(back)] = between;
    };
    helper(HelperBone::SkirtFront, HelperBone::SkirtBack, Bone::LeftUpperLeg, Bone::RightUpperLeg);
    helper(HelperBone::SkirtFrontLow, HelperBone::SkirtBackLow, Bone::LeftLowerLeg, Bone::RightLowerLeg);
    for (auto& part : parts_) {
        part.to = part.to * taller;
        part.larger *= taller;
    }
    changes_ = changes_ || taller != 1.0F;
}

BodyShape Growth::shape() const {
    BodyShape::Places places;
    for (std::size_t index = 0; index < places.size(); ++index) {
        places[index] = parts_[index].to;
    }
    return BodyShape{places};
}

}  // namespace vw::client
