#include <VWScanCore/Size/RealSize.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::scan {
namespace {

constexpr std::size_t kFewestPairs = 5;
constexpr float kMostSpread = 0.1F;

float middle(std::vector<float>& values) {
    const auto half = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::nth_element(values.begin(), half, values.end());
    return *half;
}

}  // namespace

std::optional<RealSize> find_real_size(std::span<const PicturePair> pairs) {
    std::vector<float> scales;
    for (const PicturePair& pair : pairs) {
        const avatar::Vector3 gap = pair.right - pair.left;
        const float scale = pair.lens_distance / std::hypot(gap.x, gap.y, gap.z);
        if (std::isfinite(scale) && scale > 0.0F) {
            scales.push_back(scale);
        }
    }
    if (scales.size() < kFewestPairs) {
        return std::nullopt;
    }
    RealSize size{.metres_per_unit = middle(scales), .pairs = scales.size()};
    for (float& scale : scales) {
        scale = std::abs(scale / size.metres_per_unit - 1.0F);
    }
    size.spread = middle(scales);
    if (size.spread > kMostSpread) {
        return std::nullopt;
    }
    return size;
}

}  // namespace vw::scan
