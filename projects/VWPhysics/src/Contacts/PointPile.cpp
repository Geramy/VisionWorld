#include <VWPhysics/Contacts/PointPile.hpp>

#include <algorithm>
#include <array>

namespace vw::physics {
namespace {

/// Like the deepest, but a little deeper does not change which one it is all the time.
constexpr float kSameDepth = 0.0005F;

}  // namespace

void PointPile::reduce_into(Manifold& manifold) const {
    if (count_ <= Manifold::kMostPoints) {
        for (std::size_t i = 0; i < count_; ++i) {
            manifold.points[i] = points_[i];
        }
        manifold.count = static_cast<std::uint32_t>(count_);
        return;
    }

    std::size_t deepest = 0;
    for (std::size_t i = 1; i < count_; ++i) {
        if (points_[i].gap < points_[deepest].gap - kSameDepth) {
            deepest = i;
        }
    }
    const auto& first = points_[deepest];

    std::size_t furthest = deepest;
    float most = 0.0F;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto away = points_[i].arm - first.arm;
        const auto squared = away.dot(away);
        if (squared > most) {
            most = squared;
            furthest = i;
        }
    }
    const auto& second = points_[furthest];

    // The widest triangle to either side of the line between these two.
    const auto across = manifold.normal.cross(second.arm - first.arm);
    std::size_t left = deepest;
    std::size_t right = deepest;
    float most_left = 0.0F;
    float most_right = 0.0F;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto side = across.dot(points_[i].arm - first.arm);
        if (side > most_left) {
            most_left = side;
            left = i;
        }
        if (side < most_right) {
            most_right = side;
            right = i;
        }
    }

    // Some of the four may be the same one, and all of them when every point is in one place.
    const std::array<std::size_t, Manifold::kMostPoints> chosen{deepest, furthest, left, right};
    manifold.count = 0;
    for (auto i = chosen.begin(); i != chosen.end(); ++i) {
        if (std::find(chosen.begin(), i, *i) == i) {
            manifold.points[manifold.count++] = points_[*i];
        }
    }
}

}  // namespace vw::physics
