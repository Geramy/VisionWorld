#include <VWScreen/Input/ScreenThings.hpp>

#include <algorithm>

namespace vw::client {

bool ScreenThings::is_at(const Ray& ray) const {
    // Fingers do not aim exactly either.
    constexpr float kMargin = 0.25F;
    const auto is_hit = [&](const std::optional<RoundTarget>& thing) {
        return thing && thing->hit(ray, kMargin);
    };
    return large_map.is_open() ||
           (options != nullptr && (options->row_at(ray) || options->is_on_title(ray))) ||
           is_hit(small_map) || std::ranges::any_of(buttons, is_hit) || is_on_preview(ray);
}

}  // namespace vw::client
