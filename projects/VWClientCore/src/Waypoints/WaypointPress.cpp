#include <VWClientCore/Waypoints/WaypointPress.hpp>

#include <cmath>

namespace vw::client {
namespace {

/// About as far as the other buttons, which have the same margin for eyes that do not aim exactly.
constexpr float kMetres = 1.7F;
constexpr float kMargin = 0.5F;

void find_line(const Ray& ray, std::span<const WaypointPress::Line> lines,
               std::optional<WaypointPress::Line>& nearest, float& least) {
    for (const auto& line : lines) {
        const auto spot = line.spot.hit(ray, kMargin);
        if (const auto beside = spot ? std::hypot(spot->right, spot->up) : least; beside < least) {
            least = beside;
            nearest = line;
        }
    }
}

}  // namespace

RoundTarget WaypointPress::Sign::line(std::size_t below) const {
    const auto upwards = pitch + 2.0F * half_line * static_cast<float>(below);
    const auto level = std::cos(upwards);
    const auto rise = std::sin(upwards);
    const auto sine = std::sin(yaw);
    const auto cosine = std::cos(yaw);
    const auto across = std::tan(half_width) * kMetres;
    const auto half = std::tan(half_line) * kMetres;
    return {.centre = {eyes.x() - sine * level * kMetres, eyes.y() + rise * kMetres,
                       eyes.z() - cosine * level * kMetres},
            .right = {cosine * across, 0, -sine * across},
            .up = {sine * rise * half, level * half, cosine * rise * half}};
}

std::optional<WaypointPress::Line> WaypointPress::update(PinchClaims& pinches, std::span<const Line> lines,
                                                         float seconds) {
    const bool was_pressed = button_.is_pressed();
    const auto line = was_pressed ? std::optional{pressed_} : looked_at(pinches, lines);
    const auto press = button_.update(pinches, line ? std::optional{line->spot} : std::nullopt, seconds);
    if (line) {
        pressed_ = *line;
    }
    return press != RoundButton::Press::None ? line : std::nullopt;
}

std::optional<WaypointPress::Line> WaypointPress::looked_at(const PinchClaims& pinches,
                                                            std::span<const Line> lines) {
    std::optional<Line> nearest;
    auto least = 1.0F + kMargin;
    for (const auto& pinch : {pinches.unclaimed().walking, pinches.unclaimed().other}) {
        if (pinch && pinch->ray) {
            find_line(*pinch->ray, lines, nearest, least);
        }
    }
    return nearest;
}

std::optional<WaypointPress::Line> WaypointPress::looked_at(const Ray& ray,
                                                           std::span<const Line> lines) {
    std::optional<Line> nearest;
    auto least = 1.0F + kMargin;
    find_line(ray, lines, nearest, least);
    return nearest;
}

}  // namespace vw::client
