#pragma once

#include <VWShared/Avatar/NamedTable.hpp>
#include <VWShared/Avatar/SkeletonRecords.hpp>
#include <VWSkeleton/SkeletonTables_generated.hpp>

#include <cstddef>
#include <span>

namespace vw::avatar {

/// The skeleton that every body shares; see docs/avatar/Skeleton.md. Names and their
/// meaning never change. New ones only come at the end of a list.
///
///     Skeleton::kPoints.find("head_top")          // BodyPoint::HeadTop
///     Skeleton::kPoints[BodyPoint::HeadTop].parent
struct Skeleton {
    static constexpr int kVersion = tables::kVersion;
    static constexpr float kHeightMetres = tables::kHeightMetres;
    /// Of the standard body. BodyProportions knows it for every other.
    static constexpr float kEyeHeightMetres = tables::kEyeHeightMetres;

    static constexpr auto kBones = named_table<Bone>(tables::kBones);
    static constexpr auto kHelpers = named_table<HelperBone>(tables::kHelpers);
    /// All that a body may be drawn with: the bones, and after them the helpers.
    static constexpr std::size_t kDrawnBones = kBones.size() + kHelpers.size();
    static constexpr auto kParts = named_table<BodyPart>(tables::kParts);
    static constexpr auto kFaceShapes = named_table<FaceShape>(tables::kFaceShapes);
    /// Shapes that keep joints from shrinking. Files count them on after the face shapes.
    static constexpr auto kJointShapes = named_table<JointShape>(tables::kJointShapes);
    static constexpr auto kPoints = named_table<BodyPoint>(tables::kPoints);
    static constexpr auto kSliders = named_table<LookSlider>(tables::kSliders);
    static constexpr auto kSlots = named_table<LookSlot>(tables::kSlots);

    static constexpr std::span kSliderLengths{tables::kSliderLengths};
    static constexpr std::span kDrives{tables::kDrives};
    /// The finest first.
    static constexpr std::span kLevels{tables::kLevels};

    /// Over how many radians the lead goes from one leg to the other, and how much more than
    /// the legs a skirt opens. See SkirtBones in VWClientCore.
    static constexpr float kSkirtSoftness = tables::kSkirtSoftness;
    static constexpr float kSkirtLead = tables::kSkirtLead;
};

}  // namespace vw::avatar
