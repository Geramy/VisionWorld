#include <VWClientCore/Body/TwoBones.hpp>

namespace vw::client {

using namespace body;

namespace {

/// A leg never gets quite straight, as the knee would snap.
constexpr float kStraightest = 0.996F;

}  // namespace

TwoBones::TwoBones(const Vector3& upper, const Vector3& lower, const Vector3& out, float shortest)
    : upper_(upper),
      lower_(lower),
      upper_side_(unit(cross(out, upper))),
      lower_side_(unit(cross(out, lower))),
      upper_length_(length(upper)),
      lower_length_(length(lower)),
      shortest_(shortest) {}

float TwoBones::longest() const {
    return (upper_length_ + lower_length_) * kStraightest;
}

TwoBones::Bend TwoBones::bend(const Vector3& from, const Vector3& to, const Vector3& out, float stretch) const {
    const auto upper = upper_length_ * stretch;
    const auto lower = lower_length_ * stretch;
    const auto way = unit(to - from);
    const auto distance = std::clamp(length(to - from), shortest_, longest() * stretch);
    // How far along the way the knee is, and how far beside it.
    const auto along = (distance * distance + upper * upper - lower * lower) / (2.0F * distance);
    const auto beside = std::sqrt(std::max(upper * upper - along * along, 0.0F));
    const auto ahead = unit(out - way * dot(out, way));
    const auto knee = from + way * along + ahead * beside;
    const auto side = unit(cross(ahead, way));
    return {.upper = turn_frame(upper_, upper_side_, knee - from, side),
            .lower = turn_frame(lower_, lower_side_, from + way * distance - knee, side)};
}

}  // namespace vw::client
