#include <VWClientCore/Hud/RowReach.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kMostMetres = 1.0F;
constexpr float kLeastMetres = 0.5F;
/// Once it is gone it needs more room to come back, so that it does not flicker.
constexpr float kLeastToReturn = 0.55F;
/// For the discs around their middles, also while they have grown.
constexpr float kMargin = 0.05F;

struct Stretch {
    float from = 0.0F;
    float to = kMostMetres;

    /// Keeps what lies between two sides of the box.
    void cut(float eye, float way, float half) {
        if (std::abs(way) < 1e-6F) {
            if (std::abs(eye) > half) {
                to = -1.0F;
            }
            return;
        }
        const auto one = (-half - eye) / way;
        const auto other = (half - eye) / way;
        from = std::max(from, std::min(one, other));
        to = std::min(to, std::max(one, other));
    }
};

}  // namespace

std::optional<float> RowReach::metres(const Vector3& eye, const RowPlane& row,
                                      const Vector3& half_size) {
    Stretch inside;
    for (const auto& spot : row.spots) {
        const auto way = row.ahead + row.right * spot.right + row.up * spot.up;
        inside.cut(eye.x, way.x, half_size.x - kMargin);
        inside.cut(eye.y, way.y, half_size.y - kMargin);
        inside.cut(eye.z, way.z, half_size.z - kMargin);
    }
    fits_ = inside.to >= std::max(inside.from, fits_ ? kLeastMetres : kLeastToReturn);
    return fits_ ? std::optional{inside.to} : std::nullopt;
}

}  // namespace vw::client
