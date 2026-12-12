#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/SkirtBones.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

using namespace body;
using avatar::Skeleton;

namespace {

/// How far a leg points to the front, against the hips. A leg that is raised to the side
/// points nowhere, or it would jump between front and back.
float forward(const Rotation& from_hips, const Rotation& leg) {
    const auto down = from_hips.turn(leg.turn({0.0F, -1.0F, 0.0F}));
    const auto aside = std::hypot(down.x, down.z);
    return std::atan2(aside, -down.y) * down.z / std::max(aside, 1e-6F);
}

/// The larger of two angles and a little more, without a jump when the other one takes
/// the lead.
float larger(float a, float b) {
    const auto apart = a - b;
    return (a + b + std::sqrt((1.0F + Skeleton::kSkirtLead) * apart * apart +
                              Skeleton::kSkirtSoftness * Skeleton::kSkirtSoftness)) / 2;
}

}  // namespace

std::array<SkirtBones::Placed, SkirtBones::kCount> SkirtBones::of(const Placed& hips, const Legs& legs,
                                                                  const Rest& rest) {
    const auto from_hips = hips.turn.inverse();
    const auto left_thigh = forward(from_hips, legs.left_thigh);
    const auto right_thigh = forward(from_hips, legs.right_thigh);
    const auto left_shin = forward(from_hips, legs.left_shin);
    const auto right_shin = forward(from_hips, legs.right_shin);
    const auto front = larger(left_thigh, right_thigh);
    const auto back = -larger(-left_thigh, -right_thigh);

    const auto turned = [&](float angle) { return hips.turn * about_x(-angle); };
    const auto top = hips.place + hips.turn.turn(rest.top - rest.hips);
    const auto down = rest.knees - rest.top;
    const Placed front_sheet{turned(front), top};
    const Placed back_sheet{turned(back), top};
    return {front_sheet, back_sheet,
            Placed{turned(std::min(larger(left_shin, right_shin), front)), top + front_sheet.turn.turn(down)},
            Placed{turned(std::min(-larger(-left_shin, -right_shin), back)), top + back_sheet.turn.turn(down)}};
}

}  // namespace vw::client
