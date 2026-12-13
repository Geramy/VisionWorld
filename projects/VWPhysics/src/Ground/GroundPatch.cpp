#include <VWPhysics/Ground/GroundPatch.hpp>

namespace vw::physics {

GroundPatch GroundPatch::of(const GroundWindow& window, std::span<const float> heights,
                            bool is_known) {
    constexpr auto kPoints = GroundWindow::kPoints;
    constexpr auto kMiddle = GroundWindow::kCells / 2;
    GroundPatch patch;
    patch.window = window;
    patch.is_known = is_known;
    const auto direction = [&window](std::uint32_t column, std::uint32_t row) {
        return window.piece.direction_at(window.column + column, window.row + row);
    };
    const auto middle = direction(kMiddle, kMiddle);
    const auto level = heights[std::size_t{kMiddle} * kPoints + kMiddle];
    patch.origin = globe::Place::above(middle, static_cast<double>(level));
    patch.up = Real3::from(middle);
    const auto origin = patch.origin.from_centre();
    for (std::uint32_t row = 0; row < kPoints; ++row) {
        for (std::uint32_t column = 0; column < kPoints; ++column) {
            const auto i = std::size_t{row} * kPoints + column;
            const auto away = globe::Ball::kRadiusMetres + static_cast<double>(heights[i]);
            patch.corners[i] = Real3::from(direction(column, row) * away - origin);
            const auto above = patch.corners[i].dot(patch.up);
            patch.highest = i == 0 || above > patch.highest ? above : patch.highest;
        }
    }

    // One column and one row on, along the ground, and from them the way back.
    const auto across = (direction(GroundWindow::kCells, kMiddle) - direction(0, kMiddle)) *
                        (globe::Ball::kRadiusMetres / GroundWindow::kCells);
    const auto along = (direction(kMiddle, GroundWindow::kCells) - direction(kMiddle, 0)) *
                       (globe::Ball::kRadiusMetres / GroundWindow::kCells);
    const auto u = across - middle * across.dot(middle);
    const auto v = along - middle * along.dot(middle);
    patch.turns_left = u.cross(v).dot(middle) > 0.0;
    const auto uu = u.dot(u);
    const auto uv = u.dot(v);
    const auto vv = v.dot(v);
    const auto spread = 1.0 / (uu * vv - uv * uv);
    patch.columns_per_metre = Real3::from((u * vv - v * uv) * spread);
    patch.rows_per_metre = Real3::from((v * uu - u * uv) * spread);
    return patch;
}

}  // namespace vw::physics
