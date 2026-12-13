#include <VWShared/Things/ModelForm.hpp>

#include <VWShared/Things/ImportLimits.hpp>

#include <algorithm>

namespace vw::things {

bool ModelForm::is_valid() const {
    const auto fits = [](std::int32_t side) { return side >= 0 && side <= ImportLimits::kLongestMillimetres; };
    return file != Sha256::Digest{} && bytes > 0 && bytes <= ImportLimits::kShapeBytes && triangles > 0 &&
           triangles <= ImportLimits::kTriangles && fits(made.x) && fits(made.y) && fits(made.z) && longest_made() > 0;
}

std::int32_t ModelForm::longest_made() const { return std::max({made.x, made.y, made.z}); }

ThingSize ModelForm::scaled_to(std::int32_t longest) const {
    // Whole numbers, so that every computer finds the same.
    const std::int64_t from = longest_made();
    const std::int64_t to = std::clamp(longest, ThingSize::kSmallest, ThingSize::kLargest);
    const auto scaled = [&](std::int32_t side) {
        return std::max(static_cast<std::int32_t>((side * to + from / 2) / from), ThingSize::kSmallest);
    };
    return {scaled(made.x), scaled(made.y), scaled(made.z)};
}

}  // namespace vw::things
