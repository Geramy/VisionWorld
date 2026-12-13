#pragma once

#include <VWClientCore/Body/FormFile.hpp>
#include <VWClientCore/Body/PersonFile.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <array>

namespace vw::client {

/// How somebody compares with the person that they started from.
struct Build {
    float taller = 1.0F;
    float broader = 1.0F;
};

/// What the sliders do to the height and breadth of one person. Good enough for people who
/// are far away or whose own body is still being made, and quick enough for each picture.
class BuildRule {
public:
    BuildRule() = default;
    BuildRule(const PersonFile& person, const FormFile& form);

    [[nodiscard]] Build of(const avatar::AvatarLook& look) const;

private:
    /// With a slider at its low and at its high end.
    std::array<std::array<Build, 2>, avatar::Skeleton::kSliders.size()> ends_{};
};

}  // namespace vw::client
