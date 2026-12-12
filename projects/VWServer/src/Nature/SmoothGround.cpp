#include <VWServer/Nature/SmoothGround.hpp>

#include <VWServer/Nature/CubicWeights.hpp>
#include <VWServer/Nature/LandPlan.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {

SmoothGround::SmoothGround(const Relief& relief) : cell_metres_(relief.cell_metres) {
    const auto& heights = relief.heights;
    const auto full = heights.side();
    auto left = full;
    auto right = std::size_t{0};
    auto near = full;
    auto far = std::size_t{0};
    for (std::size_t cell = 0; cell < heights.size(); ++cell) {
        if (double{heights[cell]} > LandPlan::kDeepest) {
            left = std::min(left, cell % full);
            right = std::max(right, cell % full);
            near = std::min(near, cell / full);
            far = std::max(far, cell / full);
        }
    }
    if (left > right) {
        return;
    }
    // Two cells more, so that every height that counts anywhere is kept.
    constexpr std::size_t kAround = 3;
    left -= std::min(left, kAround);
    near -= std::min(near, kAround);
    columns_ = std::min(right + kAround, full - 1) - left + 1;
    rows_ = std::min(far + kAround, full - 1) - near + 1;
    corner_x_ = relief.corner_x + static_cast<double>(left) * cell_metres_;
    corner_z_ = relief.corner_z + static_cast<double>(near) * cell_metres_;
    heights_.reserve(columns_ * rows_);
    for (std::size_t row = 0; row < rows_; ++row) {
        for (std::size_t column = 0; column < columns_; ++column) {
            const auto height = double{heights[heights.index(left + column, near + row)]};
            const auto steps = std::floor(height * kStepsPerMetre + 0.5);
            heights_.push_back(static_cast<std::int16_t>(std::clamp(steps, -32'768.0, 32'767.0)));
        }
    }
}

SmoothGround::Point SmoothGround::at(double x, double z) const {
    const auto across = (x - corner_x_) / cell_metres_;
    const auto along = (z - corner_z_) / cell_metres_;
    const auto left = std::floor(across);
    const auto near = std::floor(along);
    if (left < 1.0 || near < 1.0 || left > static_cast<double>(columns_) - 3.0 ||
        near > static_cast<double>(rows_) - 3.0) {
        return {.height = LandPlan::kDeepest};
    }
    const auto columns = CubicWeights::at(across - left);
    const auto rows = CubicWeights::at(along - near);
    const auto* row = &heights_[(static_cast<std::size_t>(near) - 1) * columns_ +
                                static_cast<std::size_t>(left) - 1];
    Point point;
    for (std::size_t j = 0; j < 4; ++j, row += columns_) {
        auto value = 0.0;
        auto slope = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            value += columns.values[i] * static_cast<double>(row[i]);
            slope += columns.slopes[i] * static_cast<double>(row[i]);
        }
        point.height += rows.values[j] * value;
        point.rise_x += rows.values[j] * slope;
        point.rise_z += rows.slopes[j] * value;
    }
    point.height /= kStepsPerMetre;
    point.rise_x /= kStepsPerMetre * cell_metres_;
    point.rise_z /= kStepsPerMetre * cell_metres_;
    return point;
}

}  // namespace vw::server
