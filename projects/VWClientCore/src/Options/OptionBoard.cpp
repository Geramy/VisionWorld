#include <VWClientCore/Options/OptionBoard.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

wire::Vec3 scaled(const wire::Vec3& v, float by) {
    return {v.x() * by, v.y() * by, v.z() * by};
}

wire::Vec3 sum(const wire::Vec3& a, const wire::Vec3& b) {
    return {a.x() + b.x(), a.y() + b.y(), a.z() + b.z()};
}

float dot(const wire::Vec3& a, const wire::Vec3& b) {
    return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
}

/// Keeps something that reaches `half` to both sides of `middle` between two edges.
float kept_between(float low, float high, float middle, float half) {
    return low + half > high - half ? (low + high) / 2 : std::clamp(middle, low + half, high - half);
}

/// How far it is from the middle of the thing to that of the board, in radians.
float way_aside(float metres_away, float half_width, const BoardFit& fit) {
    constexpr float kBeside = 3.0F * kDegree;
    const auto half_board = OptionLook::kWidth / 2 * fit.radians_per_point;
    return kBeside + std::atan2(half_width, std::max(metres_away, half_width)) + half_board;
}

/// Right and up as a head that looks this way has them.
struct Axes {
    wire::Vec3 right;
    wire::Vec3 up;
    wire::Vec3 forward;

    Axes(float yaw, float pitch)
        : right(std::cos(yaw), 0.0F, -std::sin(yaw)),
          up(std::sin(yaw) * std::sin(pitch), std::cos(pitch), std::cos(yaw) * std::sin(pitch)),
          forward(-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)) {}
};

Panel panel_at(const wire::Vec3& centre, const Axes& axes, float metres_per_point,
               const OptionLook& shown) {
    return {centre, scaled(axes.right, OptionLook::kWidth / 2 * metres_per_point),
            scaled(axes.up, shown.height() / 2 * metres_per_point)};
}

/// Faces the player.
Panel in_room(const Ray& look, float metres, float aside, const OptionLook& shown,
              const BoardFit& fit) {
    constexpr float kLowest = -35.0F * kDegree;
    constexpr float kHighest = 5.0F * kDegree;
    const auto& along = look.direction;
    const auto pitch = std::atan2(along.y(), std::hypot(along.x(), along.z()));
    const Axes axes{std::atan2(-along.x(), -along.z()) - aside, std::clamp(pitch, kLowest, kHighest)};
    return panel_at(sum(look.origin, scaled(axes.forward, metres)), axes,
                    metres * fit.radians_per_point, shown);
}

/// Parallel to the screen, so that it looks straight wherever it is.
Panel on_screen(const Ray& look, float metres, float aside, const OptionLook& shown,
                const BoardFit& fit) {
    const auto& [eye, frame] = *fit.screen;
    const Axes axes{eye.yaw, eye.pitch};
    // What is behind the player counts as far to the side.
    const auto ahead = std::max(dot(look.direction, axes.forward), 0.05F);
    const auto side = std::tan(frame.side);
    const auto x = kept_between(-side, side, dot(look.direction, axes.right) / ahead + aside,
                                OptionLook::kWidth / 2 * fit.radians_per_point);
    const auto y = kept_between(std::tan(frame.bottom), std::tan(frame.top),
                                dot(look.direction, axes.up) / ahead,
                                shown.height() / 2 * fit.radians_per_point);
    const auto way = sum(axes.forward, sum(scaled(axes.right, x), scaled(axes.up, y)));
    return panel_at(sum(look.origin, scaled(way, metres)), axes, metres * fit.radians_per_point, shown);
}

}  // namespace

OptionBoard::OptionBoard(const Ray& look, float metres_away, float half_width, Side side,
                         const OptionLook& shown, const BoardFit& fit)
    : shown_(shown) {
    constexpr float kNearest = 0.8F;
    constexpr float kFurthest = 1.5F;
    const auto metres = std::clamp(metres_away, kNearest, kFurthest);
    const auto way = way_aside(metres_away, half_width, fit);
    const auto aside = side == Side::Right ? way : -way;
    panel_ = fit.screen ? on_screen(look, metres, aside, shown, fit)
                        : in_room(look, metres, aside, shown, fit);
}

/// In points, to the middle of the row.
float OptionBoard::from_top(std::size_t row) const {
    return shown_.down_to(row + 1) - OptionLook::kRow / 2;
}

Panel OptionBoard::row(std::size_t index) const {
    const auto half_height = shown_.height() / 2;
    const auto above = 1.0F - from_top(index) / half_height;
    return {sum(panel_.centre, scaled(panel_.up, above)), panel_.right,
            scaled(panel_.up, OptionLook::kRow / 2 / half_height)};
}

void OptionBoard::move_by(const wire::Vec3& delta) {
    panel_.centre = sum(panel_.centre, delta);
}

std::optional<OptionBoard::Hit> OptionBoard::hit_of(const Ray& look) const {
    const auto width = dot(panel_.right, panel_.right);
    const auto height = dot(panel_.up, panel_.up);
    const wire::Vec3 facing{panel_.up.y() * panel_.right.z() - panel_.up.z() * panel_.right.y(),
                            panel_.up.z() * panel_.right.x() - panel_.up.x() * panel_.right.z(),
                            panel_.up.x() * panel_.right.y() - panel_.up.y() * panel_.right.x()};
    const auto towards = dot(look.direction, facing);
    const auto from_eyes = sum(panel_.centre, scaled(look.origin, -1.0F));
    const auto metres = towards > 0.0F ? dot(from_eyes, facing) / towards : -1.0F;
    if (metres <= 0.0F) {
        return std::nullopt;
    }
    const auto spot = sum(scaled(look.direction, metres), scaled(from_eyes, -1.0F));
    const auto half_width = OptionLook::kWidth / 2;
    const auto half_height = shown_.height() / 2;
    const auto beside = std::abs(dot(spot, panel_.right) / width) * half_width - half_width;
    const auto down = half_height - dot(spot, panel_.up) / height * half_height;
    return Hit{.beside_points = beside, .down_points = down};
}

bool OptionBoard::is_on_title(const Ray& look) const {
    constexpr float kMarginPoints = 24.0F;
    const auto hit = hit_of(look);
    return hit && hit->beside_points <= kMarginPoints && hit->down_points >= -kMarginPoints &&
           hit->down_points <= OptionLook::kTitle + OptionLook::kGap / 2;
}

std::optional<std::size_t> OptionBoard::row_at(const Ray& look) const {
    constexpr float kMarginPoints = 24.0F;
    if (shown_.rows == 0) {
        return std::nullopt;
    }
    const auto hit = hit_of(look);
    if (!hit) {
        return std::nullopt;
    }
    const auto below = hit->down_points - shown_.down_to(0) - OptionLook::kGap / 2;
    const auto rows_height = static_cast<float>(shown_.rows) * (OptionLook::kRow + OptionLook::kGap);
    if (hit->beside_points > kMarginPoints || below < -kMarginPoints ||
        below > rows_height + kMarginPoints) {
        return std::nullopt;
    }
    const auto index = std::floor(below / (OptionLook::kRow + OptionLook::kGap));
    return static_cast<std::size_t>(std::clamp(index, 0.0F, static_cast<float>(shown_.rows - 1)));
}

}  // namespace vw::client
