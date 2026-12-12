#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <array>

namespace vw::client {

/// Where the bones of one body are in the rest pose, in metres, with the feet on the
/// ground.
class BodyShape {
public:
    using Places = std::array<avatar::Vector3, avatar::Skeleton::kBones.size()>;
    enum class Side { Left, Right };

    /// The standard body.
    BodyShape() : BodyShape(standard_places()) {}
    explicit BodyShape(const Places& places) : places_(places) {}

    [[nodiscard]] const avatar::Vector3& place(avatar::Bone bone) const {
        return places_[static_cast<std::size_t>(bone)];
    }
    [[nodiscard]] avatar::Vector3 between(avatar::Bone from, avatar::Bone to) const {
        return place(to) - place(from);
    }

    /// What BodyPose::hips() counts in.
    [[nodiscard]] float leg_length() const { return place(avatar::Bone::Hips).y; }
    [[nodiscard]] float eye_height() const { return place(avatar::Bone::LeftEye).y; }

    /// Whether legs and arms are as long as those of a person, give or take a lot.
    /// Other bodies cannot walk.
    [[nodiscard]] bool can_walk() const {
        using enum avatar::Bone;
        const auto fits = [this](avatar::Bone from, avatar::Bone to) {
            const auto metres = body::length(between(from, to));
            return metres > 0.1F && metres < 1.5F;
        };
        return fits(LeftUpperLeg, LeftLowerLeg) && fits(LeftLowerLeg, LeftFoot) &&
               fits(RightUpperLeg, RightLowerLeg) && fits(RightLowerLeg, RightFoot) &&
               eye_height() > leg_length() && leg_length() > place(LeftFoot).y;
    }

private:
    static Places standard_places() {
        Places places;
        for (std::size_t i = 0; i < places.size(); ++i) {
            places[i] = avatar::Skeleton::kBones[avatar::Skeleton::kBones.id_at(i)].position;
        }
        return places;
    }

    Places places_;
};

}  // namespace vw::client
