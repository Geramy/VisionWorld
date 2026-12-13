#pragma once

#include <VWScanCore/Size/PicturePair.hpp>

#include <cstddef>
#include <optional>
#include <span>

namespace vw::scan {

struct RealSize {
    float metres_per_unit = 1.0F;
    /// How far the usual pair is from the middle one, as a share of it. 0.01 is one percent.
    float spread = 0.0F;
    std::size_t pairs = 0;
};

/// The size of a model made from pictures, which know no size. Nothing when the pairs are too
/// few or too different to be trusted.
[[nodiscard]] std::optional<RealSize> find_real_size(std::span<const PicturePair> pairs);

}  // namespace vw::scan
