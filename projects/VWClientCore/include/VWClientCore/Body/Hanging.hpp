#pragma once

#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWShared/Avatar/BodyProportions.hpp>
#include <VWShared/Core/Ids.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Where a thing hangs on somebody, such as glasses on a face. May be another one in every frame:
/// an animation moves it, or takes it from one bone to another.
///
///     auto glasses = Hanging::at(BodyPoint::Face, proportions);
///     glasses = glasses.onto(Bone::RightHand, bones, shape);   // the hand has reached them
struct Hanging {
    avatar::Bone bone{};
    /// From the bone to the thing's own point while the body rests, in the axes of the skeleton.
    avatar::Vector3 place;
    avatar::Rotation turn;
    /// How many times its real size. 0 for a thing that is not seen.
    float size = 1.0F;
    /// Whose bone it is, for a thing that somebody else has taken.
    std::optional<PlayerId> holder{};

    /// On one of the named points of docs/avatar/AttachThings.md, as large as that part of the body.
    [[nodiscard]] static Hanging at(avatar::BodyPoint point, const avatar::BodyProportions& proportions);

    /// The same place in the world, but from now on it follows another bone. `bones` are those of
    /// this moment.
    [[nodiscard]] Hanging onto(avatar::Bone other, std::span<const BoneFrames::Frame, BoneFrames::kCount> bones,
                               const BodyShape& shape) const;

    /// Takes a point of the thing into the world, in metres from its own point.
    [[nodiscard]] BoneFrames::Frame frame(std::span<const BoneFrames::Frame, BoneFrames::kCount> bones,
                                          const BodyShape& shape) const;
};

}  // namespace vw::client
