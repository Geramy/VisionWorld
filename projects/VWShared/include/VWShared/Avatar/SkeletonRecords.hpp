#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWSkeleton/SkeletonIds_generated.hpp>

#include <optional>
#include <string_view>

namespace vw::avatar {

/// The rows of the tables made from tools/avatar/skeleton.json, where each field is
/// explained. Positions are those of the standard body in its rest pose.
struct NameRecord {
    std::string_view name;
};

struct BoneRecord {
    std::string_view name;
    /// Empty for the hips only. Parents come before their children.
    std::optional<Bone> parent;
    Vector3 position;
    BodyPart part;
    /// Where the headset of today can measure it. A pose may know better.
    SkeletonSource source;
    /// What the distance to the parent is a part of.
    std::optional<BoneLength> length;
    /// Bodies may leave out the others. Their children then hang on their parent.
    bool required;
};

/// A bone that the app works out from the others. It is not a part of a pose.
struct HelperRecord {
    std::string_view name;
    Bone parent;
};

struct PartRecord {
    std::string_view name;
    SkeletonSource source;
};

struct PointRecord {
    std::string_view name;
    Bone parent;
    Vector3 position;
    Vector3 forward;
    Vector3 up;
    /// Its distance from the bone grows with this, and so does what is worn there.
    BoneLength scales_with;
    /// Moves with the skin when a slider changes the form, and not only with the bone.
    bool follows_skin;
    /// The server has to know where it is.
    bool server;
};

struct SliderRecord {
    std::string_view name;
    /// What its ends are like, in English.
    std::string_view low;
    std::string_view high;
    /// -1, or 0 for a slider with one direction. The other end is 1, and 0 is the
    /// standard body.
    float lowest;
    /// Moves points of the skin, and not only bones.
    bool changes_shape;
};

/// One slider makes one kind of bone this much longer at its ends.
struct SliderLengthRecord {
    LookSlider slider;
    BoneLength length;
    float at_minus_one;
    float at_one;
};

/// A face shape that also moves a bone, such as the jaw or an eye.
struct DriveRecord {
    FaceShape shape;
    Bone bone;
    Vector3 turn_axis;
    float degrees;
    Vector3 move;
};

/// A version of a person with fewer triangles than the one before.
struct LevelRecord {
    std::string_view name;
    /// Where the next one is enough, for a person of life size in the middle of a headset's view.
    float up_to_metres;
};

}  // namespace vw::avatar
