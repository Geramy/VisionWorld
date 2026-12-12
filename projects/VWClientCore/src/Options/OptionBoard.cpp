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

}  // namespace

OptionBoard::OptionBoard(const Ray& look, float metres_away, const HeadPose& head,
                         std::size_t rows)
    : rows_(rows) {
    // Text is as large as in a window at the same distance.
    constexpr float kRadiansPerPoint = 1.0F / 1360.0F;
    constexpr float kNearest = 0.8F;
    constexpr float kFurthest = 1.5F;
    constexpr float kBeside = 3.0F * kDegree;
    /// So far to the right of straight ahead, the board hangs on the left of the thing.
    constexpr float kRightIsFull = 15.0F * kDegree;
    constexpr float kLowest = -35.0F * kDegree;
    constexpr float kHighest = 5.0F * kDegree;

    const auto& along = look.direction;
    const auto yaw = std::atan2(-along.x(), -along.z());
    const auto pitch = std::clamp(std::atan2(along.y(), std::hypot(along.x(), along.z())), kLowest,
                                  kHighest);
    const auto half_width = OptionLook::kWidth / 2 * kRadiansPerPoint;
    const auto from_ahead = std::remainder(yaw - head.yaw, 2 * std::numbers::pi_v<float>);
    const auto side = from_ahead < -kRightIsFull ? 1.0F : -1.0F;
    const auto board_yaw = yaw + side * (kBeside + half_width);

    const auto metres = std::clamp(metres_away, kNearest, kFurthest);
    const auto point = metres * kRadiansPerPoint;
    const auto c = std::cos(board_yaw);
    const auto s = std::sin(board_yaw);
    const wire::Vec3 forward{-s * std::cos(pitch), std::sin(pitch), -c * std::cos(pitch)};
    const wire::Vec3 right{c, 0.0F, -s};
    const wire::Vec3 up{s * std::sin(pitch), std::cos(pitch), c * std::sin(pitch)};
    panel_ = {sum(look.origin, scaled(forward, metres)), scaled(right, OptionLook::kWidth / 2 * point),
              scaled(up, OptionLook::height(rows) / 2 * point)};
}

/// In points, to the middle of the row.
float OptionBoard::from_top(std::size_t row) const {
    return OptionLook::height(row + 1) - OptionLook::kRow / 2;
}

Panel OptionBoard::row(std::size_t index) const {
    const auto half_height = OptionLook::height(rows_) / 2;
    const auto above = 1.0F - from_top(index) / half_height;
    return {sum(panel_.centre, scaled(panel_.up, above)), panel_.right,
            scaled(panel_.up, OptionLook::kRow / 2 / half_height)};
}

std::optional<std::size_t> OptionBoard::row_at(const Ray& look) const {
    constexpr float kMarginPoints = 24.0F;
    const auto width = dot(panel_.right, panel_.right);
    const auto height = dot(panel_.up, panel_.up);
    const wire::Vec3 facing{panel_.up.y() * panel_.right.z() - panel_.up.z() * panel_.right.y(),
                            panel_.up.z() * panel_.right.x() - panel_.up.x() * panel_.right.z(),
                            panel_.up.x() * panel_.right.y() - panel_.up.y() * panel_.right.x()};
    const auto towards = dot(look.direction, facing);
    const auto from_eyes = sum(panel_.centre, scaled(look.origin, -1.0F));
    const auto metres = towards > 0.0F ? dot(from_eyes, facing) / towards : -1.0F;
    if (metres <= 0.0F || rows_ == 0) {
        return std::nullopt;
    }
    const auto spot = sum(scaled(look.direction, metres), scaled(from_eyes, -1.0F));
    const auto half_width = OptionLook::kWidth / 2;
    const auto half_height = OptionLook::height(rows_) / 2;
    const auto beside = std::abs(dot(spot, panel_.right) / width) * half_width - half_width;
    const auto down = half_height - dot(spot, panel_.up) / height * half_height;
    const auto below = down - OptionLook::kTitle - OptionLook::kGap / 2;
    const auto rows_height = static_cast<float>(rows_) * (OptionLook::kRow + OptionLook::kGap);
    if (beside > kMarginPoints || below < -kMarginPoints || below > rows_height + kMarginPoints) {
        return std::nullopt;
    }
    const auto index = std::floor(below / (OptionLook::kRow + OptionLook::kGap));
    return static_cast<std::size_t>(std::clamp(index, 0.0F, static_cast<float>(rows_ - 1)));
}

}  // namespace vw::client
