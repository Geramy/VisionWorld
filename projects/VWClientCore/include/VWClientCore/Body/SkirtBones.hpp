#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Skeleton.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <array>

namespace vw::client {

/// Works out the four bones that a skirt hangs on. A sheet in front goes with the leg that
/// is further in front, and one behind with the leg that is further behind, so the cloth
/// always lies around both legs. Nothing is kept from one picture to the next.
///
/// All turns and places are in the axes of the body, as in BodyPose, and the places at
/// rest are those of this very body.
class SkirtBones {
public:
    static constexpr std::size_t kCount = avatar::Skeleton::kHelpers.size();

    struct Placed {
        avatar::Rotation turn;
        avatar::Vector3 place;
    };
    /// How bones are turned as a whole, and not against the bone above.
    struct Legs {
        avatar::Rotation left_thigh;
        avatar::Rotation right_thigh;
        avatar::Rotation left_shin;
        avatar::Rotation right_shin;
    };
    struct Rest {
        avatar::Vector3 hips;
        /// Between the two hip joints, and between the two knees.
        avatar::Vector3 top;
        avatar::Vector3 knees;

        /// Where a helper is at rest.
        [[nodiscard]] const avatar::Vector3& of(avatar::HelperBone helper) const {
            return helper < avatar::HelperBone::SkirtFrontLow ? top : knees;
        }
    };

    /// In the order of avatar::HelperBone.
    [[nodiscard]] static std::array<Placed, kCount> of(const Placed& hips, const Legs& legs, const Rest& rest);
};

}  // namespace vw::client
