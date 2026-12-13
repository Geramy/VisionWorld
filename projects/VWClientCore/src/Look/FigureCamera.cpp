#include <VWClientCore/Look/FigureCamera.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

/// Then about two thirds of the way are done.
constexpr float kSeconds = 0.18F;

}  // namespace

FigureCamera::Aim FigureCamera::aim_at(Part part, float top) {
    if (part == Part::Face) {
        return {.height = top - 0.17F, .distance = 1.3F, .half_height = 0.23F, .half_width = 0.17F};
    }
    constexpr float kBelowSoles = 0.08F;
    constexpr float kAboveTop = 0.08F;
    return {.height = (top + kAboveTop - kBelowSoles) / 2,
            .distance = 3.4F,
            .half_height = (top + kAboveTop + kBelowSoles) / 2,
            .half_width = 0.48F};
}

void FigureCamera::advance(Part part, float top, float seconds) {
    const auto goal = aim_at(part, top);
    const auto share = std::exchange(has_begun_, true) ? 1.0F - std::exp(-seconds / kSeconds) : 1.0F;
    const auto approach = [share](float& value, float to) { value = std::lerp(value, to, share); };
    approach(aim_.height, goal.height);
    approach(aim_.distance, goal.distance);
    approach(aim_.half_height, goal.half_height);
    approach(aim_.half_width, goal.half_width);
}

FigureCamera::View FigureCamera::view(float aspect) const {
    const auto half_height = std::max(aim_.half_height, aim_.half_width / aspect);
    return {.height = aim_.height,
            .distance = aim_.distance,
            .half_height = half_height,
            .half_width = half_height * aspect};
}

}  // namespace vw::client
